// PrettyPrinter.cpp — реализация посетителя, печатающего AST (см. PrettyPrinter.h).
#include "PrettyPrinter.h"
#include <sstream>

// Строка текущего отступа.
std::string PrettyPrinterIndentVisitor::Ind() const {
    return std::string(indent, ' ');
}

// Заглушки для базовых классов: сюда попадаем только если у узла
// не переопределён Kind(). Для полноценного AST они не используются.
std::string PrettyPrinterIndentVisitor::VisitNode(Node& n) {
    return Ind() + "<node>";
}

std::string PrettyPrinterIndentVisitor::VisitExprNode(ExprNode& n) {
    return Ind() + "<expr>";
}

std::string PrettyPrinterIndentVisitor::VisitStatementNode(StatementNode& n) {
    return Ind() + "<statement>";
}

// Бинарная операция печатается инфиксно: левый операнд, оператор, правый.
// Скобки не расставляются — структура дерева уже отражает приоритеты.
std::string PrettyPrinterIndentVisitor::VisitBinOp(BinOpNode& n) {
    return n.Left->Visit(*this) + " " + n.Op + " " + n.Right->Visit(*this);
}

// Блок операторов печатается в фигурных скобках, каждый оператор — с новой строки.
// indent временно увеличивается, затем восстанавливается.
std::string PrettyPrinterIndentVisitor::VisitStatementList(StatementListNode& n) {
    std::string result = Ind() + "{";
    indent += 2;
    for (auto& st : n.Lst) {
        result += "\n" + st->Visit(*this);
    }
    indent -= 2;
    result += "\n" + Ind() + "}";
    return result;
}

// Аргументы вызова печатаются через запятую в одну строку.
std::string PrettyPrinterIndentVisitor::VisitExprList(ExprListNode& n) {
    std::string result;
    for (size_t i = 0; i < n.Lst.size(); ++i) {
        if (i > 0) result += ", ";
        result += n.Lst[i]->Visit(*this);
    }
    return result;
}

std::string PrettyPrinterIndentVisitor::VisitInt(IntNode& n) {
    return std::to_string(n.Value);
}

// Для double используем поток, чтобы получить стандартное форматирование
// (например, 20.5), а не усечённое целое.
std::string PrettyPrinterIndentVisitor::VisitDouble(DoubleNode& n) {
    std::ostringstream oss;
    oss << n.Value;
    return oss.str();
}

std::string PrettyPrinterIndentVisitor::VisitBool(BoolNode& n) {
    return n.Value ? "true" : "false";
}

std::string PrettyPrinterIndentVisitor::VisitString(StringNode& n) {
    // Печатаем как строковый литерал.
    return "\"" + n.Value + "\"";
}

std::string PrettyPrinterIndentVisitor::VisitId(IdNode& n) {
    return n.Name;
}

std::string PrettyPrinterIndentVisitor::VisitAssign(AssignNode& n) {
    return Ind() + n.Ident->Name + " := " + n.Expr->Visit(*this);
}

// if-else печатается в стиле исходного языка: then/else без двоеточия.
// Ветка else выводится только если она реально есть в дереве.
std::string PrettyPrinterIndentVisitor::VisitIf(IfNode& n) {
    std::string result = Ind() + "if " + n.Condition->Visit(*this) + " then\n";
    indent += 2;
    result += n.ThenStat->Visit(*this);
    indent -= 2;

    if (n.ElseStat) {
        result += "\n" + Ind() + "else\n";
        indent += 2;
        result += n.ElseStat->Visit(*this);
        indent -= 2;
    }
    return result;
}

// Тело цикла печатается с отступом на одну «ступень» глубже.
std::string PrettyPrinterIndentVisitor::VisitWhile(WhileNode& n) {
    std::string result = Ind() + "while " + n.Condition->Visit(*this) + " do\n";
    indent += 2;
    result += n.Stat->Visit(*this);
    indent -= 2;
    return result;
}

// Вызов процедуры — это оператор, поэтому он получает текущий отступ.
std::string PrettyPrinterIndentVisitor::VisitProcCall(ProcCallNode& n) {
    return Ind() + n.Name->Name + "(" + n.Pars->Visit(*this) + ")";
}

// Вызов функции — часть выражения, поэтому отступ не добавляется:
// он уже учтён родительским узлом.
std::string PrettyPrinterIndentVisitor::VisitFuncCall(FuncCallNode& n) {
    return n.Name->Name + "(" + n.Pars->Visit(*this) + ")";
}
