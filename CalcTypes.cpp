// CalcTypes.cpp — реализация «чистых» функций вычисления типов.
#include "CalcTypes.h"

#include <string>

bool IsNumericType(SemanticType type) {
    return type == SemanticType::IntType || type == SemanticType::DoubleType;
}

bool AreTypesCompatibleForOp(const std::string& op,
                             SemanticType leftType,
                             SemanticType rightType) {
    // Арифметика: оба операнда должны быть числами.
    // '+' дополнительно поддерживает конкатенацию строк.
    if (op == "+") {
        return (IsNumericType(leftType) && IsNumericType(rightType)) ||
               (leftType == SemanticType::StringType && rightType == SemanticType::StringType);
    }
    if (op == "-" || op == "*" || op == "/") {
        return IsNumericType(leftType) && IsNumericType(rightType);
    }

    // Логические операции: оба операнда bool.
    if (op == "&&" || op == "||") {
        return leftType == SemanticType::BoolType && rightType == SemanticType::BoolType;
    }

    // Равенство/неравенство: для одинаковых поддерживаемых типов.
    if (op == "==" || op == "!=") {
        if (leftType != rightType) return false;
        return leftType == SemanticType::IntType || leftType == SemanticType::DoubleType ||
               leftType == SemanticType::BoolType || leftType == SemanticType::StringType;
    }

    // Порядковые сравнения: числа или строки (лексикографически).
    if (op == "<" || op == "<=" || op == ">" || op == ">=") {
        return (IsNumericType(leftType) && IsNumericType(rightType)) ||
               (leftType == SemanticType::StringType && rightType == SemanticType::StringType);
    }

    return false;
}

// Тип переменной фиксируется при первом присваивании (как в Python-подобной
// модели "тип нельзя менять"). Поэтому для обычных переменных допускается
// только точное совпадение типов. ObjectType оставлен как служебный для
// встроенных (например, параметров print/println).
bool AssignComparable(SemanticType leftVar, SemanticType rightExpr) {
    if (leftVar == rightExpr) return true;
    if (leftVar == SemanticType::ObjectType &&
        rightExpr != SemanticType::NoType && rightExpr != SemanticType::BadType)
        return true;
    return false;
}

// Посетитель, который только вычисляет тип выражения.
// Для неизвестных/базовых узлов возвращает BadType.
class TypeCalcVisitor : public IVisitor<SemanticType> {
private:
    SymbolTable& Symbols;

public:
    explicit TypeCalcVisitor(SymbolTable& symbols) : Symbols(symbols) {}

    SemanticType VisitNode(Node&) override { return SemanticType::BadType; }
    SemanticType VisitExprNode(ExprNode&) override { return SemanticType::BadType; }
    SemanticType VisitStatementNode(StatementNode&) override { return SemanticType::BadType; }
    SemanticType VisitStatementList(StatementListNode&) override { return SemanticType::BadType; }
    SemanticType VisitExprList(ExprListNode&) override { return SemanticType::BadType; }
    SemanticType VisitAssign(AssignNode&) override { return SemanticType::BadType; }
    SemanticType VisitIf(IfNode&) override { return SemanticType::BadType; }
    SemanticType VisitWhile(WhileNode&) override { return SemanticType::BadType; }
    SemanticType VisitProcCall(ProcCallNode&) override { return SemanticType::BadType; }

    SemanticType VisitInt(IntNode&) override { return SemanticType::IntType; }
    SemanticType VisitDouble(DoubleNode&) override { return SemanticType::DoubleType; }
    SemanticType VisitBool(BoolNode&) override { return SemanticType::BoolType; }
    SemanticType VisitString(StringNode&) override { return SemanticType::StringType; }

    SemanticType VisitId(IdNode& n) override {
        const SymbolInfo* sym = Symbols.Find(n.Name);
        return sym == nullptr ? SemanticType::BadType : sym->Type;
    }

    SemanticType VisitFuncCall(FuncCallNode& n) override {
        const SymbolInfo* sym = Symbols.Find(NormalizeCallName(n.Name->Name));
        return sym == nullptr ? SemanticType::BadType : sym->Type;
    }

    SemanticType VisitBinOp(BinOpNode& n) override {
        return CalcTypeHelper(n, Symbols);
    }
};

SemanticType GetPureType(ExprNode& ex, SymbolTable& symbols) {
    TypeCalcVisitor visitor(symbols);
    return ex.Visit(visitor);
}

// Тип бинарной операции вычисляется без проверок: несовместимость
// операндов обнаруживается отдельно в SemanticCheckVisitor::VisitBinOp.
SemanticType CalcTypeHelper(BinOpNode& bin, SymbolTable& symbols) {
    const SemanticType leftType = GetPureType(*bin.Left, symbols);
    const SemanticType rightType = GetPureType(*bin.Right, symbols);

    // Деление всегда даёт double (как и в CalcTypes.pas).
    if (bin.Op == "/") return SemanticType::DoubleType;

    if (bin.Op == "+") {
        if (leftType == SemanticType::StringType && rightType == SemanticType::StringType)
            return SemanticType::StringType;
        if (leftType == SemanticType::IntType && rightType == SemanticType::IntType)
            return SemanticType::IntType;
        return SemanticType::DoubleType;
    }

    if (bin.Op == "-" || bin.Op == "*") {
        if (leftType == SemanticType::IntType && rightType == SemanticType::IntType)
            return SemanticType::IntType;
        return SemanticType::DoubleType;
    }

    if (bin.Op == "&&" || bin.Op == "||" ||
        bin.Op == "==" || bin.Op == "!=" ||
        bin.Op == "<" || bin.Op == "<=" || bin.Op == ">" || bin.Op == ">=") {
        return SemanticType::BoolType;
    }

    return SemanticType::BadType;
}
