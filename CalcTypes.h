// CalcTypes.h — вычисление и сравнение типов без побочных проверок.
//
// Аналог модуля CalcTypes из Ver1-3_SemanticCheck:
//   * GetPureType/CalcTypeHelper — «чистое» вычисление типа выражения;
//   * AreTypesCompatibleForOp   — можно ли применить операцию к типам;
//   * AssignComparable          — можно ли присвоить значение переменной.
// Само сообщение об ошибке выдаёт SemanticCheckVisitor, а не эти функции.
#pragma once
#include "ASTNodes.h"
#include "SymbolTable.h"

bool IsNumericType(SemanticType type);

bool AreTypesCompatibleForOp(const std::string& op,
                             SemanticType leftType,
                             SemanticType rightType);

bool AssignComparable(SemanticType leftVar, SemanticType rightExpr);

SemanticType GetPureType(ExprNode& ex, SymbolTable& symbols);
SemanticType CalcTypeHelper(BinOpNode& bin, SymbolTable& symbols);
