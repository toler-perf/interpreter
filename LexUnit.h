// LexUnit.h — лексер конкретного учебного языка.
//
// Наследует всю механику чтения из LexerBase<TokenType> и добавляет:
//   * перечисление TokenType — все возможные токены языка;
//   * таблицы ключевых слов и односимвольных токенов;
//   * распознавание идентификаторов, чисел, строк и операторов.
//
// Поддерживается синтаксис в духе PascalABC.NET:
//   if/then/else, while/do, :=, арифметика, сравнения, вызовы процедур и функций.
#pragma once
#include "LexUnitBase.h"
#include <unordered_map>
#include <string>

// Типы токенов языка.
// Сгруппированы по смыслу, чтобы было проще читать таблицы переходов.
enum class TokenType {
    // Литералы и идентификаторы
    Int, DoubleLiteral, StringLiteral,
    Id,

    // Арифметика и доступ к полям
    Plus, Minus, Multiply, Divide, Dot,

    // Разделители и скобки
    Semicolon, LPar, RPar, LBrace, RBrace, Comma, Colon,

    // Присваивания: =, +=, -=, *=, /=
    Assign, AssignPlus, AssignMinus, AssignMult, AssignDiv,

    // Сравнения
    Equal, Less, LessEqual, Greater, GreaterEqual, NotEqual,

    // Логические операции
    tkAnd, tkOr, tkNot,

    // Служебные
    Eof,

    // Ключевые слова
    tkTrue, tkFalse, tkIf, tkThen, tkElse, tkWhile, tkDo
};

// Конкретный лексер: превращает текст программы в поток токенов.
class Lexer : public LexerBase<TokenType> {
private:
    // Таблица «ключевое слово -> тип токена». Всё остальное — идентификатор Id.
    std::unordered_map<std::string, TokenType> Keywords;
    // Односимвольные токены (скобки, запятая, точка с запятой и т.п.).
    std::unordered_map<char, TokenType> SingleChar;

    // Вспомогательная функция для операторов вида :=, ==, <=:
    // если следующий символ next, возвращает токен two, иначе — one.
    TokenT<TokenType> OneOrTwo(char next, TokenType two, TokenType one);

    // Распознаёт идентификатор или ключевое слово.
    TokenT<TokenType> ScanIdentifier();

    // Распознаёт строковый литерал в двойных кавычках.
    TokenT<TokenType> ScanString();

    // Распознаёт целое или вещественное число.
    TokenT<TokenType> ScanNumber();

    // Распознаёт символ-оператор или разделитель.
    TokenT<TokenType> ScanSymbol();

protected:
    // Пропускает пробелы и строчные комментарии // ...
    void SkipTrivia() override;

    TokenType EofType() const override;

    // Диспетчер: по первому символу выбирает нужный Scan-метод.
    TokenT<TokenType> ScanToken() override;

public:
    explicit Lexer(const std::string& code);
};
