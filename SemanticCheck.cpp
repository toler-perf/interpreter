// SemanticCheck.cpp — реализация семантического посетителя (см. SemanticCheck.h).
#include "SemanticCheck.h"

#include <string>


bool SemanticCheckVisitor::CheckExpressionType(ExprNode& ex, SemanticType expectedType) {
    const SemanticType actualType = GetExpressionType(ex);
    if (!AssignComparable(expectedType, actualType)) {
        SemanticError("Ожидался тип " + SemanticTypeToString(expectedType) +
                      ", но получен " + SemanticTypeToString(actualType),
                      ex.Pos);
    }
    return true;
}

SemanticType SemanticCheckVisitor::GetExpressionType(ExprNode& ex) {
    return GetPureType(ex, Symbols);
}

void SemanticCheckVisitor::VisitBinOp(BinOpNode& n) {
    // Сначала проверяем подвыражения, затем совместимость их типов.
    n.Left->Visit(*this);
    n.Right->Visit(*this);

    const SemanticType leftType = GetExpressionType(*n.Left);
    const SemanticType rightType = GetExpressionType(*n.Right);

    if (!AreTypesCompatibleForOp(n.Op, leftType, rightType)) {
        SemanticError("Операция '" + n.Op + "' не определена для типов " +
                      SemanticTypeToString(leftType) + " и " +
                      SemanticTypeToString(rightType),
                      n.Pos);
    }
}

void SemanticCheckVisitor::VisitId(IdNode& n) {
    const SymbolInfo* sym = Symbols.Find(n.Name);
    if (sym == nullptr) {
        SemanticError("Идентификатор '" + n.Name + "' не определен", n.Pos);
    }
    if (sym->Kind != SymbolKind::VarName) {
        SemanticError("'" + n.Name + "' не является переменной", n.Pos);
    }
    n.VarIndex = sym->VarIndex;
}

void SemanticCheckVisitor::VisitAssign(AssignNode& n) {
    n.Expr->Visit(*this);

    const SemanticType exprType = GetExpressionType(*n.Expr);
    if (exprType == SemanticType::BadType || exprType == SemanticType::NoType) {
        SemanticError("Не удалось определить тип выражения", n.Expr->Pos);
    }

    SymbolInfo* target = Symbols.Find(n.Ident->Name);
    if (target == nullptr) {
        Symbols.DeclareVariable(n.Ident->Name, exprType);
        target = Symbols.Find(n.Ident->Name);
        n.Ident->VarIndex = target->VarIndex;
        return;
    }

    if (target->Kind != SymbolKind::VarName) {
        SemanticError("'" + n.Ident->Name + "' не является именем переменной",
                      n.Ident->Pos);
    }

    CheckExpressionType(*n.Expr, target->Type);
    n.Ident->VarIndex = target->VarIndex;
}

void SemanticCheckVisitor::VisitIf(IfNode& n) {
    n.Condition->Visit(*this);
    CheckExpressionType(*n.Condition, SemanticType::BoolType);

    n.ThenStat->Visit(*this);
    if (n.ElseStat) n.ElseStat->Visit(*this);
}

void SemanticCheckVisitor::VisitWhile(WhileNode& n) {
    n.Condition->Visit(*this);
    CheckExpressionType(*n.Condition, SemanticType::BoolType);

    n.Stat->Visit(*this);
}

void SemanticCheckVisitor::CheckCallArguments(ExprListNode& args, const SymbolInfo& sym,
                                              const std::string& callName,
                                              const Position& pos) {
    const size_t actualCount = args.Lst.size();
    const size_t expectedCount = sym.Params.size();

    const bool countOk = sym.Variadic ? actualCount >= expectedCount
                                      : actualCount == expectedCount;
    if (!countOk) {
        SemanticError("Несоответствие количества параметров при вызове '" +
                      callName + "'", pos);
    }

    if (expectedCount == 0) return;

    for (size_t i = 0; i < actualCount; ++i) {
        // У вариадической процедуры последний тип параметра повторяется.
        const SemanticType expectedType =
            sym.Variadic ? sym.Params.back() : sym.Params[i];

        const SemanticType actualType = GetExpressionType(*args.Lst[i]);
        bool ok = AssignComparable(expectedType, actualType);
        // Удобство для встроенных: sqrt(double) принимает и int.
        if (!ok && expectedType == SemanticType::DoubleType && actualType == SemanticType::IntType) {
            ok = true;
        }
        if (!ok) {
            SemanticError("Тип аргумента '" + SemanticTypeToString(actualType) +
                          "' не соответствует типу формального параметра '" +
                          SemanticTypeToString(expectedType) + "'",
                          args.Lst[i]->Pos);
        }
    }
}

void SemanticCheckVisitor::VisitProcCall(ProcCallNode& n) {
    if (!n.Pars) {
        SemanticError("Отсутствует список аргументов", n.Pos);
    }
    for (auto& arg : n.Pars->Lst) arg->Visit(*this);

    const std::string name = NormalizeCallName(n.Name->Name);
    const SymbolInfo* sym = Symbols.Find(name);
    if (sym == nullptr) {
        SemanticError("Процедура с именем '" + n.Name->Name + "' не определена",
                      n.Name->Pos);
    }

    if (sym->Kind == SymbolKind::VarName) {
        SemanticError("'" + n.Name->Name + "' не является именем процедуры",
                      n.Name->Pos);
    }
    if (sym->Kind == SymbolKind::FuncName) {
        SemanticError("Попытка вызвать функцию '" + n.Name->Name +
                      "' как процедуру", n.Name->Pos);
    }

    CheckCallArguments(*n.Pars, *sym, name, n.Name->Pos);
}

void SemanticCheckVisitor::VisitFuncCall(FuncCallNode& n) {
    if (!n.Pars) {
        SemanticError("Отсутствует список аргументов", n.Pos);
    }
    for (auto& arg : n.Pars->Lst) arg->Visit(*this);

    const std::string name = NormalizeCallName(n.Name->Name);
    const SymbolInfo* sym = Symbols.Find(name);
    if (sym == nullptr) {
        SemanticError("Функция с именем '" + n.Name->Name + "' не определена",
                      n.Name->Pos);
    }

    if (sym->Kind == SymbolKind::VarName) {
        SemanticError("'" + n.Name->Name + "' не является именем функции",
                      n.Name->Pos);
    }
    if (sym->Kind == SymbolKind::ProcName || sym->Type == SemanticType::NoType) {
        SemanticError("Попытка вызвать процедуру '" + n.Name->Name +
                      "' как функцию", n.Name->Pos);
    }

    CheckCallArguments(*n.Pars, *sym, name, n.Name->Pos);
}
