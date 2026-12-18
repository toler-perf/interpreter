// ParseUnitBase.h — обобщённая основа рекурсивного спуска.
//
// ParserBase<TokenType> инкапсулирует работу с потоком токенов:
//   * хранит текущий токен (curToken);
//   * предоставляет проверки At/Check/IsMatch/Requires;
//   * формирует понятные сообщения о неожиданных токенах.
//
// Конкретный парсер (ParseUnit.h) наследуется от этого класса и описывает
// грамматику методами вида Statement(), Expr(), Term() и т.д.
#pragma once
#include "Common.h"
#include "LexUnitBase.h"
#include <vector>
#include <string>

template <typename TokenType>
class ParserBase {
protected:
    ILexer<TokenType>* lex;              // Источник токенов (владение не передаётся)
    int current = 0;                     // Номер текущего токена (для отладки/диагностики)
    TokenT<TokenType> curToken;          // Токен, который сейчас рассматривает парсер

    // Преобразует тип токена в строку для сообщений об ошибках.
    // В базовой версии это число; конкретный парсер может переопределить метод.
    virtual std::string TokenTypeToString(TokenType tt) const;

public:
    explicit ParserBase(ILexer<TokenType>* lexer);

    // Парсер не владеет лексером, поэтому деструктор не удаляет lex.
    virtual ~ParserBase();

    // Возвращает текущий токен, не сдвигая позицию.
    TokenT<TokenType> PeekToken() const;
    TokenT<TokenType> CurrentToken() const;
    bool IsAtEnd() const;

    // Возвращает текущий токен и переходит к следующему.
    TokenT<TokenType> NextLexem();

    // Истина, если текущий токен имеет один из перечисленных типов.
    bool At(const std::vector<TokenType>& types) const;

    // Проверяет, что текущий токен — один из types; иначе бросает SyntaxException.
    void Check(const std::vector<TokenType>& types);

    // Если текущий токен подходит — «съедает» его и возвращает true.
    bool IsMatch(const std::vector<TokenType>& types);

    // Требует токен одного из types и возвращает его; иначе — ошибка.
    TokenT<TokenType> Requires(const std::vector<TokenType>& types);

    // Бросает SyntaxException со списком ожидаемых токенов.
    [[noreturn]] void ExpectedError(const std::vector<TokenType>& types);
};
