// SemanticCheck.h — семантический контроль AST перед исполнением.
#pragma once
#include "ASTNodes.h"
#include "AutoVisitor.h"
#include "CalcTypes.h"
#include "SymbolTable.h"
#include <unordered_set>

class SemanticCheckVisitor : public AutoVisitor {
private:
    SymbolTable Symbols;
    // Индексы переменных, получивших значение на всех путях до текущей точки.
    std::unordered_set<int> Initialized;

    // Возвращает true, если типы совместимы; иначе бросает SemanticException.
    bool CheckExpressionType(ExprNode& ex, SemanticType expectedType);

    SemanticType GetExpressionType(ExprNode& ex);

    // Проверяет число и типы фактических аргументов по описанию символа.
    void CheckCallArguments(ExprListNode& args, const SymbolInfo& sym,
                            const std::string& callName, const Position& pos);

public:
    const SymbolTable& GetSymbolTable() const { return Symbols; }

    void VisitBinOp(BinOpNode& n) override;
    void VisitId(IdNode& n) override;
    void VisitAssign(AssignNode& n) override;
    void VisitIf(IfNode& n) override;
    void VisitWhile(WhileNode& n) override;
    void VisitProcCall(ProcCallNode& n) override;
    void VisitFuncCall(FuncCallNode& n) override;
};
