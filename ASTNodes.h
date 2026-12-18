// ASTNodes.h — абстрактное синтаксическое дерево (AST).
//
// Дерево строится парсером (ParseUnit.h) и обходится посетителями
// (например, PrettyPrinter). Иерархия классов:
//
//   Node
//    ├── ExprNode                 выражения
//    │    ├── BinOpNode           бинарная операция
//    │    ├── IntNode             целый литерал
//    │    ├── DoubleNode          вещественный литерал
//    │    ├── IdNode              имя переменной
//    │    └── FuncCallNode        вызов функции
//    ├── StatementNode            операторы
//    │    ├── StatementListNode   последовательность операторов
//    │    ├── AssignNode          присваивание
//    │    ├── IfNode              ветвление
//    │    ├── WhileNode           цикл
//    │    └── ProcCallNode        вызов процедуры
//    └── ExprListNode             список выражений (аргументы вызова)
//
// Для обхода используется классический паттерн «Посетитель» (IVisitor<T>):
// логика обработки узлов вынесена из самих узлов в отдельные классы.
#pragma once
#include "Common.h"
#include <memory>
#include <string>
#include <utility>
#include <vector>

// Предварительные объявления: позволяют ссылаться на классы до их определения.
class Node;
class ExprNode;
class StatementNode;
class BinOpNode;
class StatementListNode;
class ExprListNode;
class IntNode;
class DoubleNode;
class BoolNode;
class StringNode;
class IdNode;
class AssignNode;
class IfNode;
class WhileNode;
class ProcCallNode;
class FuncCallNode;
struct ExecutionContext;

template <typename T>
class IVisitor;

// Метка конкретного вида узла.
// Используется в DispatchVisit для выбора нужного метода посетителя
// без применения dynamic_cast.
enum class NodeKind {
    Node, Expr, Statement,       // базовые категории
    BinOp, StatementList, ExprList,
    Int, Double, Bool, String, Id,
    Assign, If, While,
    ProcCall, FuncCall
};

// Базовый узел AST.
// Хранит позицию в исходнике — она нужна для сообщений об ошибках
// и для инструментов вроде pretty printer.
class Node {
public:
    Position Pos;

    virtual ~Node() = default;

    // Каждый наследник переопределяет Kind(), возвращая свою метку.
    virtual NodeKind Kind() const { return NodeKind::Node; }

    // Запускает обход данного узла указанным посетителем.
    // Реализация находится ниже (после DispatchVisit).
    template <typename T>
    T Visit(IVisitor<T>& v);
};

// Интерфейс посетителя.
// T — тип результата обхода (например, std::string у PrettyPrinter).
// Для каждого вида узла объявлен отдельный метод VisitXxx.
template <typename T>
class IVisitor {
public:
    virtual ~IVisitor() = default;

    virtual T VisitNode(Node& n) = 0;
    virtual T VisitExprNode(ExprNode& n) = 0;
    virtual T VisitStatementNode(StatementNode& n) = 0;
    virtual T VisitBinOp(BinOpNode& n) = 0;
    virtual T VisitStatementList(StatementListNode& n) = 0;
    virtual T VisitExprList(ExprListNode& n) = 0;
    virtual T VisitInt(IntNode& n) = 0;
    virtual T VisitDouble(DoubleNode& n) = 0;
    virtual T VisitBool(BoolNode& n) = 0;
    virtual T VisitString(StringNode& n) = 0;
    virtual T VisitId(IdNode& n) = 0;
    virtual T VisitAssign(AssignNode& n) = 0;
    virtual T VisitIf(IfNode& n) = 0;
    virtual T VisitWhile(WhileNode& n) = 0;
    virtual T VisitProcCall(ProcCallNode& n) = 0;
    virtual T VisitFuncCall(FuncCallNode& n) = 0;
};

// Базовый класс всех выражений (то, что имеет значение).
class ExprNode : public Node {
public:
    NodeKind Kind() const override { return NodeKind::Expr; }
    // Универсальное вычисление (поддерживает int/double/bool/string).
    virtual RuntimeValue eval(ExecutionContext& ctx) const = 0;
    // Быстрый числовой путь: используется в арифметических hot path.
    // Возвращает false для нечисловых значений.
    virtual bool tryEvalNumber(ExecutionContext& ctx, double& out) const {
        RuntimeValue v = eval(ctx);
        if (!v.IsNumeric()) return false;
        out = v.AsDouble();
        return true;
    }
};

// Базовый класс всех операторов (то, что выполняется).
class StatementNode : public Node {
public:
    NodeKind Kind() const override { return NodeKind::Statement; }
    virtual void execute(ExecutionContext& ctx) const = 0;
};

// Бинарная операция: Left Op Right.
// Op хранится строкой в том виде, в каком он пришёл из лексера (+, -, == и т.п.).
class BinOpNode : public ExprNode {
public:
    std::unique_ptr<ExprNode> Left;
    std::unique_ptr<ExprNode> Right;
    std::string Op;

    BinOpNode(std::unique_ptr<ExprNode> left, std::unique_ptr<ExprNode> right,
              std::string op, Position pos = {});
    NodeKind Kind() const override { return NodeKind::BinOp; }
    RuntimeValue eval(ExecutionContext& ctx) const override;
    bool tryEvalNumber(ExecutionContext& ctx, double& out) const override;
};

// Последовательность операторов (тело программы или блок в фигурных скобках).
class StatementListNode : public StatementNode {
public:
    std::vector<std::unique_ptr<StatementNode>> Lst;

    // Добавляет оператор в конец списка, забирая владение.
    void Add(std::unique_ptr<StatementNode> st);
    NodeKind Kind() const override { return NodeKind::StatementList; }
    void execute(ExecutionContext& ctx) const override;
};

// Список выражений — используется для аргументов вызова.
class ExprListNode : public Node {
public:
    std::vector<std::unique_ptr<ExprNode>> Lst;

    void Add(std::unique_ptr<ExprNode> ex);
    NodeKind Kind() const override { return NodeKind::ExprList; }
};

// Целочисленный литерал.
class IntNode : public ExprNode {
public:
    int Value;

    IntNode(int value, Position pos = {});
    NodeKind Kind() const override { return NodeKind::Int; }
    RuntimeValue eval(ExecutionContext& ctx) const override;
    bool tryEvalNumber(ExecutionContext& ctx, double& out) const override;
};

// Вещественный литерал.
class DoubleNode : public ExprNode {
public:
    double Value;

    DoubleNode(double value, Position pos = {});
    NodeKind Kind() const override { return NodeKind::Double; }
    RuntimeValue eval(ExecutionContext& ctx) const override;
    bool tryEvalNumber(ExecutionContext& ctx, double& out) const override;
};

// Логический литерал.
class BoolNode : public ExprNode {
public:
    bool Value;

    BoolNode(bool value, Position pos = {});
    NodeKind Kind() const override { return NodeKind::Bool; }
    RuntimeValue eval(ExecutionContext& ctx) const override;
};

// Строковый литерал.
class StringNode : public ExprNode {
public:
    std::string Value;

    StringNode(std::string value, Position pos = {});
    NodeKind Kind() const override { return NodeKind::String; }
    RuntimeValue eval(ExecutionContext& ctx) const override;
};

// Имя переменной/функции/процедуры.
class IdNode : public ExprNode {
public:
    std::string Name;
    int VarIndex = -1;  // Индекс переменной в runtime-векторе; -1 для имён вызовов

    IdNode(std::string name, Position pos = {});
    NodeKind Kind() const override { return NodeKind::Id; }
    RuntimeValue eval(ExecutionContext& ctx) const override;
    bool tryEvalNumber(ExecutionContext& ctx, double& out) const override;
};

// Присваивание: Ident := Expr.
class AssignNode : public StatementNode {
public:
    std::unique_ptr<IdNode> Ident;   // Куда присваиваем
    std::unique_ptr<ExprNode> Expr;  // Что присваиваем

    AssignNode(std::unique_ptr<IdNode> ident, std::unique_ptr<ExprNode> expr, Position pos = {});
    NodeKind Kind() const override { return NodeKind::Assign; }
    void execute(ExecutionContext& ctx) const override;
};

// Условный оператор if-then-else.
// ElseStat может быть nullptr, если ветки else нет.
class IfNode : public StatementNode {
public:
    std::unique_ptr<ExprNode> Condition;
    std::unique_ptr<StatementNode> ThenStat;
    std::unique_ptr<StatementNode> ElseStat;  // nullptr, если else отсутствует

    IfNode(std::unique_ptr<ExprNode> condition,
           std::unique_ptr<StatementNode> thenStat,
           std::unique_ptr<StatementNode> elseStat,
           Position pos = {});
    NodeKind Kind() const override { return NodeKind::If; }
    void execute(ExecutionContext& ctx) const override;
};

// Цикл while-do.
class WhileNode : public StatementNode {
public:
    std::unique_ptr<ExprNode> Condition;
    std::unique_ptr<StatementNode> Stat;  // Тело цикла

    WhileNode(std::unique_ptr<ExprNode> condition,
              std::unique_ptr<StatementNode> stat,
              Position pos = {});
    NodeKind Kind() const override { return NodeKind::While; }
    void execute(ExecutionContext& ctx) const override;
};

// Вызов процедуры как отдельный оператор: Name(Pars).
class ProcCallNode : public StatementNode {
public:
    std::unique_ptr<IdNode> Name;
    std::unique_ptr<ExprListNode> Pars;

    ProcCallNode(std::unique_ptr<IdNode> name, std::unique_ptr<ExprListNode> pars, Position pos = {});
    NodeKind Kind() const override { return NodeKind::ProcCall; }
    void execute(ExecutionContext& ctx) const override;
};

// Вызов функции как выражение: Name(Pars).
class FuncCallNode : public ExprNode {
public:
    std::unique_ptr<IdNode> Name;
    std::unique_ptr<ExprListNode> Pars;

    FuncCallNode(std::unique_ptr<IdNode> name, std::unique_ptr<ExprListNode> pars, Position pos = {});
    NodeKind Kind() const override { return NodeKind::FuncCall; }
    RuntimeValue eval(ExecutionContext& ctx) const override;
};

// Диспетчеризация: по NodeKind выбирает соответствующий метод посетителя
// и приводит указатель к нужному производному типу.
// Такой подход быстрее dynamic_cast и не требует RTTI.
template <typename T>
T DispatchVisit(IVisitor<T>& v, Node* n) {
    switch (n->Kind()) {
        case NodeKind::Expr: return v.VisitExprNode(*static_cast<ExprNode*>(n));
        case NodeKind::Statement: return v.VisitStatementNode(*static_cast<StatementNode*>(n));
        case NodeKind::BinOp: return v.VisitBinOp(*static_cast<BinOpNode*>(n));
        case NodeKind::StatementList: return v.VisitStatementList(*static_cast<StatementListNode*>(n));
        case NodeKind::ExprList: return v.VisitExprList(*static_cast<ExprListNode*>(n));
        case NodeKind::Int: return v.VisitInt(*static_cast<IntNode*>(n));
        case NodeKind::Double: return v.VisitDouble(*static_cast<DoubleNode*>(n));
        case NodeKind::Bool: return v.VisitBool(*static_cast<BoolNode*>(n));
        case NodeKind::String: return v.VisitString(*static_cast<StringNode*>(n));
        case NodeKind::Id: return v.VisitId(*static_cast<IdNode*>(n));
        case NodeKind::Assign: return v.VisitAssign(*static_cast<AssignNode*>(n));
        case NodeKind::If: return v.VisitIf(*static_cast<IfNode*>(n));
        case NodeKind::While: return v.VisitWhile(*static_cast<WhileNode*>(n));
        case NodeKind::ProcCall: return v.VisitProcCall(*static_cast<ProcCallNode*>(n));
        case NodeKind::FuncCall: return v.VisitFuncCall(*static_cast<FuncCallNode*>(n));
        case NodeKind::Node:
        default: return v.VisitNode(*n);
    }
}

// Node::Visit определён после DispatchVisit, потому что использует его.
template <typename T>
T Node::Visit(IVisitor<T>& v) {
    return DispatchVisit(v, this);
}

// --- Удобные фабрики узлов ---
// Сокращают код парсера и делают создание узлов более декларативным.

inline std::unique_ptr<BinOpNode> Bin(std::unique_ptr<ExprNode> left, const std::string& op,
                                      std::unique_ptr<ExprNode> right, Position pos = {}) {
    return std::make_unique<BinOpNode>(std::move(left), std::move(right), op, pos);
}

inline std::unique_ptr<AssignNode> Ass(std::unique_ptr<IdNode> ident,
                                       std::unique_ptr<ExprNode> expr, Position pos = {}) {
    return std::make_unique<AssignNode>(std::move(ident), std::move(expr), pos);
}

inline std::unique_ptr<IdNode> Id(const std::string& name, Position pos = {}) {
    return std::make_unique<IdNode>(name, pos);
}

inline std::unique_ptr<DoubleNode> Num(double value, Position pos = {}) {
    return std::make_unique<DoubleNode>(value, pos);
}

inline std::unique_ptr<BoolNode> Bool(bool value, Position pos = {}) {
    return std::make_unique<BoolNode>(value, pos);
}

inline std::unique_ptr<StringNode> Str(std::string value, Position pos = {}) {
    return std::make_unique<StringNode>(std::move(value), pos);
}

inline std::unique_ptr<IfNode> Iff(std::unique_ptr<ExprNode> cond,
                                   std::unique_ptr<StatementNode> th,
                                   std::unique_ptr<StatementNode> el, Position pos = {}) {
    return std::make_unique<IfNode>(std::move(cond), std::move(th), std::move(el), pos);
}

inline std::unique_ptr<WhileNode> Wh(std::unique_ptr<ExprNode> cond,
                                     std::unique_ptr<StatementNode> body, Position pos = {}) {
    return std::make_unique<WhileNode>(std::move(cond), std::move(body), pos);
}

inline std::unique_ptr<ProcCallNode> ProcCall(std::unique_ptr<IdNode> name,
                                              std::unique_ptr<ExprListNode> exlist, Position pos = {}) {
    return std::make_unique<ProcCallNode>(std::move(name), std::move(exlist), pos);
}

// Фабрики списков (реализованы в ASTNodes.cpp).
std::unique_ptr<StatementListNode> StL(std::vector<std::unique_ptr<StatementNode>> ss);
std::unique_ptr<ExprListNode> ExL(std::vector<std::unique_ptr<ExprNode>> ee);
