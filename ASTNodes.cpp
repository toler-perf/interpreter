// ASTNodes.cpp — конструкторы узлов AST и фабрики списков.
//
// Большинство конструкторов просто сохраняют поля и позицию.
// Владение дочерними узлами передаётся через std::move(unique_ptr),
// поэтому дерево не копируется и не течёт.
#include "ASTNodes.h"
#include "Interpreter.h"
#include <cmath>
#include <limits>

BinOpNode::BinOpNode(std::unique_ptr<ExprNode> left, std::unique_ptr<ExprNode> right,
                     std::string op, Position pos)
    : Left(std::move(left)), Right(std::move(right)), Op(std::move(op)) {
    Pos = pos;
}

// Добавление оператора в конец списка с передачей владения.
void StatementListNode::Add(std::unique_ptr<StatementNode> st) {
    Lst.push_back(std::move(st));
}

// Добавление выражения-аргумента в конец списка.
void ExprListNode::Add(std::unique_ptr<ExprNode> ex) {
    Lst.push_back(std::move(ex));
}

IntNode::IntNode(int64_t value, Position pos) : Value(value) {
    Pos = pos;
}

DoubleNode::DoubleNode(double value, Position pos) : Value(value) {
    Pos = pos;
}

BoolNode::BoolNode(bool value, Position pos) : Value(value) {
    Pos = pos;
}

StringNode::StringNode(std::string value, Position pos) : Value(std::move(value)) {
    Pos = pos;
}

IdNode::IdNode(std::string name, Position pos) : Name(std::move(name)) {
    Pos = pos;
}

AssignNode::AssignNode(std::unique_ptr<IdNode> ident, std::unique_ptr<ExprNode> expr, Position pos)
    : Ident(std::move(ident)), Expr(std::move(expr)) {
    Pos = pos;
}

IfNode::IfNode(std::unique_ptr<ExprNode> condition,
               std::unique_ptr<StatementNode> thenStat,
               std::unique_ptr<StatementNode> elseStat,
               Position pos)
    : Condition(std::move(condition)), ThenStat(std::move(thenStat)), ElseStat(std::move(elseStat)) {
    Pos = pos;
}

WhileNode::WhileNode(std::unique_ptr<ExprNode> condition,
                     std::unique_ptr<StatementNode> stat,
                     Position pos)
    : Condition(std::move(condition)), Stat(std::move(stat)) {
    Pos = pos;
}

ProcCallNode::ProcCallNode(std::unique_ptr<IdNode> name, std::unique_ptr<ExprListNode> pars, Position pos)
    : Name(std::move(name)), Pars(std::move(pars)) {
    Pos = pos;
}

FuncCallNode::FuncCallNode(std::unique_ptr<IdNode> name, std::unique_ptr<ExprListNode> pars, Position pos)
    : Name(std::move(name)), Pars(std::move(pars)) {
    Pos = pos;
}

// Создаёт узел-список и сразу переносит в него готовый вектор операторов.
std::unique_ptr<StatementListNode> StL(std::vector<std::unique_ptr<StatementNode>> ss) {
    auto result = std::make_unique<StatementListNode>();
    result->Lst = std::move(ss);
    return result;
}

// Аналогично для списка выражений.
std::unique_ptr<ExprListNode> ExL(std::vector<std::unique_ptr<ExprNode>> ee) {
    auto result = std::make_unique<ExprListNode>();
    result->Lst = std::move(ee);
    return result;
}

// --- Реализации виртуального исполнения ---
// eval/execute реализуют быстрый путь исполнения без visitor-диспетчеризации.


RuntimeValue IntNode::eval(ExecutionContext&) const {
    return RuntimeValue::MakeInt(Value);
}
bool IntNode::tryEvalNumber(ExecutionContext&, double& out) const {
    out = static_cast<double>(Value);
    return true;
}

RuntimeValue DoubleNode::eval(ExecutionContext&) const {
    return RuntimeValue::MakeDouble(Value);
}
bool DoubleNode::tryEvalNumber(ExecutionContext&, double& out) const {
    out = Value;
    return true;
}

RuntimeValue BoolNode::eval(ExecutionContext&) const {
    return RuntimeValue::MakeBool(Value);
}

RuntimeValue StringNode::eval(ExecutionContext&) const {
    return RuntimeValue::MakeString(Value);
}

RuntimeValue IdNode::eval(ExecutionContext& ctx) const {
    if (VarIndex < 0 || static_cast<size_t>(VarIndex) >= ctx.Vars.size()) {
        SemanticError("Неизвестная переменная '" + Name + "'", Pos);
    }
    return ctx.Vars[static_cast<size_t>(VarIndex)];
}
bool IdNode::tryEvalNumber(ExecutionContext& ctx, double& out) const {
    if (VarIndex < 0 || static_cast<size_t>(VarIndex) >= ctx.Vars.size()) {
        SemanticError("Неизвестная переменная '" + Name + "'", Pos);
    }
    const RuntimeValue& v = ctx.Vars[static_cast<size_t>(VarIndex)];
    if (!v.IsNumeric()) return false;
    out = v.AsDouble();
    return true;
}

static RuntimeValue MakeBool(bool v) { return RuntimeValue::MakeBool(v); }

// Проверяем границы до операции, чтобы само вычисление не переполнило int64_t.
static int64_t CheckedArithmetic(int64_t a, int64_t b, const std::string& op, Position pos) {
    constexpr auto low = std::numeric_limits<int64_t>::min();
    constexpr auto high = std::numeric_limits<int64_t>::max();
    if (op == "+") {
        if ((b > 0 && a > high - b) || (b < 0 && a < low - b))
            SemanticError("Переполнение при сложении целых чисел", pos);
        return a + b;
    }
    if (op == "-") {
        if ((b > 0 && a < low + b) || (b < 0 && a > high + b))
            SemanticError("Переполнение при вычитании целых чисел", pos);
        return a - b;
    }
    if (a == 0 || b == 0) return 0;
    const bool overflow = a > 0
        ? (b > 0 ? a > high / b : b < low / a)
        : (b > 0 ? a < low / b : a < high / b);
    if (overflow) SemanticError("Переполнение при умножении целых чисел", pos);
    return a * b;
}

RuntimeValue BinOpNode::eval(ExecutionContext& ctx) const {
    const std::string& op = Op;

    // Арифметика: вычисляем операнды один раз (важно для hot path).
    if (op == "+" || op == "-" || op == "*" || op == "/") {
        const RuntimeValue lv = Left->eval(ctx);
        const RuntimeValue rv = Right->eval(ctx);

        if (lv.IsInt() && rv.IsInt()) {
            const int64_t a = lv.num.i;
            const int64_t b = rv.num.i;
            if (op != "/") return RuntimeValue::MakeInt(CheckedArithmetic(a, b, op, Pos));
            if (b == 0) SemanticError("Деление на ноль", Pos);
            return RuntimeValue::MakeDouble(static_cast<double>(a) / static_cast<double>(b));
        }

        if (lv.IsNumeric() && rv.IsNumeric()) {
            const double a = lv.AsDouble();
            const double b = rv.AsDouble();
            if (op == "+") return RuntimeValue::MakeDouble(a + b);
            if (op == "-") return RuntimeValue::MakeDouble(a - b);
            if (op == "*") return RuntimeValue::MakeDouble(a * b);
            if (b == 0.0) SemanticError("Деление на ноль", Pos);
            return RuntimeValue::MakeDouble(a / b);
        }

        if (op == "+" && lv.IsString() && rv.IsString()) {
            return RuntimeValue::MakeString(lv.s + rv.s);
        }

        SemanticError("Операция '" + op + "' применима только к числам" +
                      (op == "+" ? " или строкам" : ""), Pos);
    }

    // Логические операции.
    if (op == "&&" || op == "||") {
        RuntimeValue lv = Left->eval(ctx);
        RuntimeValue rv = Right->eval(ctx);
        if (!lv.IsBool() || !rv.IsBool()) {
            SemanticError("Логическая операция '" + op + "' требует bool операнды", Pos);
        }
        if (op == "&&") return MakeBool(lv.num.b && rv.num.b);
        return MakeBool(lv.num.b || rv.num.b);
    }

    // Сравнения.
    RuntimeValue lv = Left->eval(ctx);
    RuntimeValue rv = Right->eval(ctx);

    if (op == "==" || op == "!=") {
        bool eq = false;
        if (lv.kind != rv.kind) {
            // Разные типы считаются не равными (типы должны совпадать по семантике).
            eq = false;
        } else if (lv.IsInt()) eq = lv.num.i == rv.num.i;
        else if (lv.IsDouble()) eq = lv.num.d == rv.num.d;
        else if (lv.IsBool()) eq = lv.num.b == rv.num.b;
        else if (lv.IsString()) eq = lv.s == rv.s;
        return MakeBool(op == "==" ? eq : !eq);
    }

    if (op == "<" || op == "<=" || op == ">" || op == ">=") {
        if (lv.IsString() && rv.IsString()) {
            const auto& a = lv.s;
            const auto& b = rv.s;
            if (op == "<") return MakeBool(a < b);
            if (op == "<=") return MakeBool(a <= b);
            if (op == ">") return MakeBool(a > b);
            return MakeBool(a >= b);
        }
        if (!lv.IsNumeric() || !rv.IsNumeric()) {
            SemanticError("Сравнение '" + op + "' применимо только к числам или строкам", Pos);
        }
        // Если оба int — сравниваем как int (точно), иначе как double.
        if (lv.IsInt() && rv.IsInt()) {
            int64_t a = lv.num.i, b = rv.num.i;
            if (op == "<") return MakeBool(a < b);
            if (op == "<=") return MakeBool(a <= b);
            if (op == ">") return MakeBool(a > b);
            return MakeBool(a >= b);
        }
        double a = lv.AsDouble();
        double b = rv.AsDouble();
        if (op == "<") return MakeBool(a < b);
        if (op == "<=") return MakeBool(a <= b);
        if (op == ">") return MakeBool(a > b);
        return MakeBool(a >= b);
    }

    SemanticError("Неизвестная операция '" + op + "'", Pos);
}

RuntimeValue FuncCallNode::eval(ExecutionContext& ctx) const {
    const std::string name = ToLowerName(Name->Name);

    if (name == "sqrt") {
        if (!Pars || Pars->Lst.size() != 1) {
            SemanticError("Функция sqrt требует один аргумент", Pos);
        }
        RuntimeValue arg = Pars->Lst[0]->eval(ctx);
        if (!arg.IsNumeric()) {
            SemanticError("Аргумент sqrt должен быть числом", Pos);
        }
        double value = arg.AsDouble();
        if (value < 0.0) {
            SemanticError("Аргумент sqrt должен быть неотрицательным", Pos);
        }
        return RuntimeValue::MakeDouble(std::sqrt(value));
    }

    if (name == "readline") {
        if (Pars && !Pars->Lst.empty()) {
            SemanticError("Функция readLine не принимает аргументов", Pos);
        }
        ctx.Out.flush();
        return RuntimeValue::MakeString(ReadLineValue(ctx.In, Pos));
    }

    if (name == "readint") {
        if (Pars && !Pars->Lst.empty()) {
            SemanticError("Функция readInt не принимает аргументов", Pos);
        }
        ctx.Out.flush();
        return RuntimeValue::MakeInt(ReadIntValue(ctx.In, Pos));
    }

    if (name == "readdouble") {
        if (Pars && !Pars->Lst.empty()) {
            SemanticError("Функция readDouble не принимает аргументов", Pos);
        }
        ctx.Out.flush();
        return RuntimeValue::MakeDouble(ReadDoubleValue(ctx.In, Pos));
    }

    SemanticError("Неизвестная функция '" + Name->Name + "'", Pos);
}

void StatementListNode::execute(ExecutionContext& ctx) const {
    for (const auto& st : Lst) {
        st->execute(ctx);
    }
}

void AssignNode::execute(ExecutionContext& ctx) const {
    const RuntimeValue value = Expr->eval(ctx);
    if (Ident->VarIndex < 0 || static_cast<size_t>(Ident->VarIndex) >= ctx.Vars.size()) {
        SemanticError("Неизвестная переменная '" + Ident->Name + "'", Ident->Pos);
    }
    ctx.Vars[static_cast<size_t>(Ident->VarIndex)] = value;
}

void IfNode::execute(ExecutionContext& ctx) const {
    RuntimeValue cond = Condition->eval(ctx);
    if (cond.IsBool() ? cond.num.b : (cond.IsNumeric() ? cond.AsDouble() != 0.0 : !cond.s.empty())) {
        ThenStat->execute(ctx);
    } else if (ElseStat) {
        ElseStat->execute(ctx);
    }
}

void WhileNode::execute(ExecutionContext& ctx) const {
    while (true) {
        RuntimeValue cond = Condition->eval(ctx);
        bool ok = cond.IsBool() ? cond.num.b : (cond.IsNumeric() ? cond.AsDouble() != 0.0 : !cond.s.empty());
        if (!ok) break;
        Stat->execute(ctx);
    }
}

void ProcCallNode::execute(ExecutionContext& ctx) const {
    const std::string name = ToLowerName(Name->Name);

    if (name == "print" || name == "println") {
        if (!Pars || Pars->Lst.empty()) {
            SemanticError("Процедура " + Name->Name + " требует хотя бы один аргумент", Pos);
        }
        for (size_t i = 0; i < Pars->Lst.size(); ++i) {
            if (i > 0) ctx.Out << ' ';
            PrintRuntimeValue(ctx.Out, Pars->Lst[i]->eval(ctx));
        }
        if (name == "println") {
            ctx.Out << '\n';
        }
        return;
    }

    SemanticError("Неизвестная процедура '" + Name->Name + "'", Pos);
}
