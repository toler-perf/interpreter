// AutoVisitor.h — посетитель по умолчанию, обходящий AST без проверок.
//
// Аналог AutoVisitorUnit.pas из Ver1-3_SemanticCheck. Реализует все методы
// IVisitor<void>: для листьев ничего не делает, для составных узлов
// рекурсивно посещает детей. Наследники переопределяют только нужные
// методы, как это делает SemanticCheckVisitor.
#pragma once
#include "ASTNodes.h"

class AutoVisitor : public IVisitor<void> {
public:
    void VisitNode(Node&) override;
    void VisitExprNode(ExprNode&) override;
    void VisitStatementNode(StatementNode&) override;
    void VisitInt(IntNode&) override;
    void VisitDouble(DoubleNode&) override;
    void VisitBool(BoolNode&) override;
    void VisitString(StringNode&) override;
    void VisitId(IdNode&) override;

    void VisitBinOp(BinOpNode& n) override;
    void VisitStatementList(StatementListNode& n) override;
    void VisitExprList(ExprListNode& n) override;
    void VisitAssign(AssignNode& n) override;
    void VisitIf(IfNode& n) override;
    void VisitWhile(WhileNode& n) override;
    void VisitProcCall(ProcCallNode& n) override;
    void VisitFuncCall(FuncCallNode& n) override;
};
