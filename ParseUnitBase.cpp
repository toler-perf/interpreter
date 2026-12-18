// ParseUnitBase.cpp — реализация обобщённой основы парсера (см. ParseUnitBase.h).
#include "ParseUnitBase.h"
#include "LexUnit.h"

// По умолчанию тип токена выводится как его числовой код.
// Конкретный парсер может переопределить метод и печатать имена токенов.
template <typename TokenType>
std::string ParserBase<TokenType>::TokenTypeToString(TokenType tt) const {
    return std::to_string(static_cast<int>(tt));
}

// В конструкторе сразу читаем первый токен, чтобы curToken всегда был валиден.
template <typename TokenType>
ParserBase<TokenType>::ParserBase(ILexer<TokenType>* lexer) : lex(lexer) {
    NextLexem();
}

template <typename TokenType>
ParserBase<TokenType>::~ParserBase() = default;

// PeekToken и CurrentToken сейчас делают одно и то же.
// PeekToken оставлен как более явное имя для «посмотреть, не съедая».
template <typename TokenType>
TokenT<TokenType> ParserBase<TokenType>::PeekToken() const {
    return curToken;
}

template <typename TokenType>
TokenT<TokenType> ParserBase<TokenType>::CurrentToken() const {
    return curToken;
}

// Конец файла определяется по типу текущего токена.
template <typename TokenType>
bool ParserBase<TokenType>::IsAtEnd() const {
    return lex->TokenTypeIsEof(curToken.Typ);
}

// Возвращает текущий токен и подтягивает следующий из лексера.
// Счётчик current увеличивается только пока не достигнут EOF,
// чтобы он отражал реальное число прочитанных токенов.
template <typename TokenType>
TokenT<TokenType> ParserBase<TokenType>::NextLexem() {
    TokenT<TokenType> result = curToken;
    curToken = lex->NextToken();
    if (!IsAtEnd()) {
        current += 1;
    }
    return result;
}

// Проверка «текущий токен входит в заданное множество».
template <typename TokenType>
bool ParserBase<TokenType>::At(const std::vector<TokenType>& types) const {
    for (TokenType typ : types) {
        if (curToken.Typ == typ) return true;
    }
    return false;
}

// Check не продвигает парсер: он лишь гарантирует, что текущий токен допустим.
template <typename TokenType>
void ParserBase<TokenType>::Check(const std::vector<TokenType>& types) {
    if (!At(types)) {
        ExpectedError(types);
    }
}

// «Мягкое» сопоставление: если токен подходит — съедаем и сообщаем об этом.
template <typename TokenType>
bool ParserBase<TokenType>::IsMatch(const std::vector<TokenType>& types) {
    if (At(types)) {
        NextLexem();
        return true;
    }
    return false;
}

// «Жёсткое» сопоставление: токен обязателен.
template <typename TokenType>
TokenT<TokenType> ParserBase<TokenType>::Requires(const std::vector<TokenType>& types) {
    if (At(types)) {
        return NextLexem();
    } else {
        ExpectedError(types);
        // ExpectedError помечен [[noreturn]], но компилятору всё равно нужен
        // синтаксически достижимый return.
        return curToken;
    }
}

// Формирует сообщение вида "5 или 7 ожидалось, но найдено 12".
// Здесь типы токенов выводятся числами; наследник может сделать вывод читаемым.
template <typename TokenType>
void ParserBase<TokenType>::ExpectedError(const std::vector<TokenType>& types) {
    std::string expectedStr;
    for (size_t i = 0; i < types.size(); ++i) {
        expectedStr += TokenTypeToString(types[i]);
        if (i < types.size() - 1) expectedStr += " или ";
    }
    SyntaxError(expectedStr + " ожидалось, но найдено " + TokenTypeToString(curToken.Typ), curToken.Pos);
}

// Явное инстанцирование для используемого набора токенов.
template class ParserBase<TokenType>;
