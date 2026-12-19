// ParseUnit.h — синтаксический анализатор (рекурсивный спуск).
//
// Грамматика языка в упрощённом виде (EBNF):
//
//   program      := statementList EOF
//   statementList:= statement (';' statement)*
//   statement    := 'if' expr 'then' statement ('else' statement)?
//                 | 'while' expr 'do' statement
//                 | '{' statementList '}'
//                 | ident '=' expr
//                 | ident '(' [expr (',' expr)*] ')'
//   exprList     := [expr (',' expr)*]
//   expr         := comp (('<' | '<=' | '>' | '>=' | '==' | '!=') comp)*
//   comp         := term (('+' | '-' | '||') term)*
//   term         := factor (('*' | '/' | '&&') factor)*
//   factor       := INT | DOUBLE | STRING | 'True' | 'False' | '(' expr ')' | ident | ident '(' exprList ')'
//
// Цепочка expr -> comp -> term -> factor задаёт приоритеты операций:
// сравнения самые «слабые», затем сложение/вычитание, затем умножение/деление.
// Все методы возвращают владеющие указатели (unique_ptr) на узлы AST.
#pragma once
#include "ASTNodes.h"
#include "LexUnit.h"
#include "ParseUnitBase.h"
#include <memory>

// Конкретный парсер языка. Наследует работу с токенами из ParserBase.
class Parser : public ParserBase<TokenType> {
public:
    explicit Parser(ILexer<TokenType>* lexer);

    // Точка входа: разбирает весь текст до EOF.
    std::unique_ptr<StatementNode> MainProgram();
    // Последовательность операторов, разделённых ';'.
    std::unique_ptr<StatementNode> StatementList();
    // Один оператор (if/while/блок/присваивание/вызов процедуры).
    std::unique_ptr<StatementNode> Statement();
    // Список выражений через запятую (аргументы вызова).
    std::unique_ptr<ExprListNode> ExprList();
    // Идентификатор (имя переменной/процедуры/функции).
    std::unique_ptr<IdNode> Ident();
    // Выражения по уровням приоритета.
    std::unique_ptr<ExprNode> Expr();    // сравнения
    std::unique_ptr<ExprNode> Comp();    // сложение/вычитание/логическое ИЛИ
    std::unique_ptr<ExprNode> Term();    // умножение/деление/логическое И
    std::unique_ptr<ExprNode> Factor();  // литералы, скобки, имена, вызовы
};
