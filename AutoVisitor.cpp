// AutoVisitor.cpp — реализация обхода по умолчанию (см. AutoVisitor.h).
#include "AutoVisitor.h"

void AutoVisitor::VisitNode(Node&) {}
void AutoVisitor::VisitExprNode(ExprNode&) {}
void AutoVisitor::VisitStatementNode(StatementNode&) {}
void AutoVisitor::VisitInt(IntNode&) {}
void AutoVisitor::VisitDouble(DoubleNode&) {}
void AutoVisitor::VisitBool(BoolNode&) {}
void AutoVisitor::VisitString(StringNode&) {}
void AutoVisitor::VisitId(IdNode&) {}

void AutoVisitor::VisitBinOp(BinOpNode& n) {
    n.Left->Visit(*this);
    n.Right->Visit(*this);
}

void AutoVisitor::VisitStatementList(StatementListNode& n) {
    for (auto& st : n.Lst) {
        st->Visit(*this);
    }
}

void AutoVisitor::VisitExprList(ExprListNode& n) {
    for (auto& ex : n.Lst) {
        ex->Visit(*this);
    }
}

void AutoVisitor::VisitAssign(AssignNode& n) {
    n.Ident->Visit(*this);
    n.Expr->Visit(*this);
}

void AutoVisitor::VisitIf(IfNode& n) {
    n.Condition->Visit(*this);
    n.ThenStat->Visit(*this);
    if (n.ElseStat) n.ElseStat->Visit(*this);
}

void AutoVisitor::VisitWhile(WhileNode& n) {
    n.Condition->Visit(*this);
    n.Stat->Visit(*this);
}

void AutoVisitor::VisitProcCall(ProcCallNode& n) {
    // Имя процедуры не посещаем как обычный идентификатор:
    // иначе вызов print(...) требовал бы объявления переменной print.
    if (n.Pars) n.Pars->Visit(*this);
}

void AutoVisitor::VisitFuncCall(FuncCallNode& n) {
    if (n.Pars) n.Pars->Visit(*this);
}
