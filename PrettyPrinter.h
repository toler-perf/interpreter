// PrettyPrinter.h — вывод AST в виде форматированного текста.
//
// Класс реализует IVisitor<std::string>: каждый метод обхода возвращает
// строковое представление узла. Результаты вложенных вызовов склеиваются,
// поэтому достаточно вызвать root->Visit(pp), чтобы получить весь текст.
//
// Отступы хранятся в поле indent и увеличиваются при входе в блоки
// (тело if/while, фигурные скобки).
#pragma once
#include "ASTNodes.h"
#include <string>

// Посетитель, печатающий дерево с отступами.
class PrettyPrinterIndentVisitor : public IVisitor<std::string> {
private:
    int indent = 0;  // Текущий отступ в пробелах

    // Возвращает строку из indent пробелов.
    std::string Ind() const;

public:
    std::string VisitNode(Node& n) override;
    std::string VisitExprNode(ExprNode& n) override;
    std::string VisitStatementNode(StatementNode& n) override;
    std::string VisitBinOp(BinOpNode& n) override;
    std::string VisitStatementList(StatementListNode& n) override;
    std::string VisitExprList(ExprListNode& n) override;
    std::string VisitInt(IntNode& n) override;
    std::string VisitDouble(DoubleNode& n) override;
    std::string VisitBool(BoolNode& n) override;
    std::string VisitString(StringNode& n) override;
    std::string VisitId(IdNode& n) override;
    std::string VisitAssign(AssignNode& n) override;
    std::string VisitIf(IfNode& n) override;
    std::string VisitWhile(WhileNode& n) override;
    std::string VisitProcCall(ProcCallNode& n) override;
    std::string VisitFuncCall(FuncCallNode& n) override;
};
