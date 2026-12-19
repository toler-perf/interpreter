// LexUnitBase.cpp — реализация обобщённого лексера (см. LexUnitBase.h).
//
// Все методы шаблонные, поэтому их определения находятся в .cpp,
// а в конце файла явно инстанцируются для TokenType из LexUnit.h.
#include "LexUnit.h"

// Конструктор по умолчанию: нужен для поля curToken в парсере.
template <typename TTok>
TokenT<TTok>::TokenT() = default;

// Основной конструктор токена: тип + позиция + значение.
template <typename TTok>
TokenT<TTok>::TokenT(TTok typ, Position pos, std::variant<std::string, int64_t, double> value)
    : Typ(typ), Pos(pos), Value(value) {}

// Перегрузки ниже позволяют создавать токен, не указывая тип variant вручную:
// компилятор сам выберет нужную альтернативу.
template <typename TTok>
TokenT<TTok>::TokenT(TTok typ, Position pos, const std::string& value)
    : Typ(typ), Pos(pos), Value(value) {}

template <typename TTok>
TokenT<TTok>::TokenT(TTok typ, Position pos, int64_t value)
    : Typ(typ), Pos(pos), Value(value) {}

template <typename TTok>
TokenT<TTok>::TokenT(TTok typ, Position pos, double value)
    : Typ(typ), Pos(pos), Value(value) {}

// Виртуальный деструктор интерфейса: нужен для корректного удаления
// наследников через указатель на ILexer.
template <typename TTok>
ILexer<TTok>::~ILexer() = default;

template <typename TTok>
Position LexerBase<TTok>::CurrentPosition() const {
    return {line, column};
}

// Курсор дошёл до конца текста.
template <typename TTok>
bool LexerBase<TTok>::IsAtEnd() const {
    return cur >= code.length();
}

// Текст текущего токена — подстрока от его начала до текущего курсора.
template <typename TTok>
std::string LexerBase<TTok>::GetTokenText() const {
    return code.substr(tokenStart, cur - tokenStart);
}

// Фиксируем начало токена: запоминаем индекс и позицию.
// Вызывается после пропуска пробелов/комментариев.
template <typename TTok>
void LexerBase<TTok>::StartToken() {
    tokenStart = cur;
    tokenPos = CurrentPosition();
}

// Универсальный цикл чтения: продвигаемся, пока предикат истинен.
template <typename TTok>
void LexerBase<TTok>::ReadWhile(const std::function<bool(char)>& pred) {
    while (!IsAtEnd() && pred(PeekChar())) {
        NextChar();
    }
}

// Пробельные символы не являются токенами и просто пропускаются.
template <typename TTok>
void LexerBase<TTok>::SkipWhitespace() {
    ReadWhile([](char c) {
        return c == ' ' || c == '\t' || c == '\n' || c == '\r';
    });
}

// Базовая версия пропускает только пробелы.
// Конкретный лексер переопределяет метод и добавляет комментарии.
template <typename TTok>
void LexerBase<TTok>::SkipTrivia() {
    SkipWhitespace();
}

// Возвращает текущий символ и сдвигает курсор.
// При переходе через '\n' обновляются строка и столбец — это основа
// корректных позиций в сообщениях об ошибках.
template <typename TTok>
char LexerBase<TTok>::NextChar() {
    char result = PeekChar();
    if (result == '\0') return result;
    if (result == '\n') {
        line += 1;
        column = 1;
    } else {
        // Курсор идёт по байтам UTF-8, столбец — по единицам UTF-16 для .NET.
        const auto byte = static_cast<unsigned char>(result);
        if ((byte & 0xC0) != 0x80) {
            column += byte >= 0xF0 ? 2 : 1;
        }
    }
    cur += 1;
    return result;
}

// Условное «съедание» символа: используется для двухсимвольных операторов
// (==, <=, != и т.п.) и для проверки закрывающей кавычки.
template <typename TTok>
bool LexerBase<TTok>::IsMatch(char expected) {
    if (PeekChar() != expected) return false;
    NextChar();
    return true;
}

// '\0' как признак конца текста позволяет не проверять IsAtEnd() в каждом месте.
template <typename TTok>
char LexerBase<TTok>::PeekChar() const {
    return IsAtEnd() ? '\0' : code[cur];
}

// Аналогично PeekChar, но на один символ вперёд (нужно для // и чисел с точкой).
template <typename TTok>
char LexerBase<TTok>::PeekNextChar() const {
    return (cur + 1 >= code.length()) ? '\0' : code[cur + 1];
}

template <typename TTok>
bool LexerBase<TTok>::IsDigit(char c) const {
    return c >= '0' && c <= '9';
}

template <typename TTok>
bool LexerBase<TTok>::IsIdentStart(char c) const {
    // Поддержка латиницы, '_' и кириллицы (в UTF-8 байты кириллицы >= 128)
    return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || c == '_' || (static_cast<unsigned char>(c) >= 128);
}

// Идентификатор может содержать цифры, но не начинаться с них.
template <typename TTok>
bool LexerBase<TTok>::IsIdentPart(char c) const {
    return IsIdentStart(c) || IsDigit(c);
}

// По умолчанию суффиксов у чисел нет; языки могут переопределить хук.
template <typename TTok>
void LexerBase<TTok>::ReadNumberSuffix() {}

// Читает число: целую часть, затем — если после точки есть цифра —
// дробную часть. Точка без цифры после неё числом не считается
// (например, "1." может быть числом и обращением к полю — решает конкретный язык).
template <typename TTok>
std::string LexerBase<TTok>::ReadNumber() {
    ReadWhile([this](char c) { return IsDigit(c); });
    if (PeekChar() == '.' && IsDigit(PeekNextChar())) {
        NextChar();  // съедаем точку
        ReadWhile([this](char c) { return IsDigit(c); });
    }
    ReadNumberSuffix();
    return GetTokenText();
}

// Первый символ идентификатора обязателен, остальные читаются по правилу IsIdentPart.
template <typename TTok>
std::string LexerBase<TTok>::ReadIdentifier() {
    if (IsIdentStart(PeekChar())) {
        NextChar();
        ReadWhile([this](char c) { return IsIdentPart(c); });
    }
    return GetTokenText();
}

// Читает строку вместе с ограничивающими кавычками.
// Если закрывающая кавычка не найдена до конца файла — это лексическая ошибка.
template <typename TTok>
std::string LexerBase<TTok>::ReadString(char quoteChar) {
    if (IsMatch(quoteChar)) {
        while (PeekChar() != quoteChar && !IsAtEnd()) {
            NextChar();
        }
        if (!IsMatch(quoteChar)) {
            LexerError("Незавершенная строковая константа", tokenPos);
        }
    }
    return GetTokenText();
}

// Фабрики токенов: позиция и текст берутся из состояния лексера,
// поэтому вызывающий код не дублирует эту информацию.
template <typename TTok>
TokenT<TTok> LexerBase<TTok>::MakeToken(TTok tt) {
    return TokenT<TTok>(tt, tokenPos, GetTokenText());
}

template <typename TTok>
TokenT<TTok> LexerBase<TTok>::MakeToken(TTok tt, const std::string& value) {
    return TokenT<TTok>(tt, tokenPos, value);
}

template <typename TTok>
TokenT<TTok> LexerBase<TTok>::MakeToken(TTok tt, int64_t value) {
    return TokenT<TTok>(tt, tokenPos, value);
}

template <typename TTok>
TokenT<TTok> LexerBase<TTok>::MakeToken(TTok tt, double value) {
    return TokenT<TTok>(tt, tokenPos, value);
}

template <typename TTok>
LexerBase<TTok>::LexerBase(const std::string& code) : code(code) {}

// Главный алгоритм получения токена:
//   1) пропустить пробелы и комментарии;
//   2) запомнить начало токена;
//   3) если текст закончился — вернуть EOF;
//   4) иначе распознать токен в ScanToken() наследника.
template <typename TTok>
TokenT<TTok> LexerBase<TTok>::NextToken() {
    SkipTrivia();
    StartToken();
    if (IsAtEnd()) {
        return MakeToken(EofType(), "Eof");
    }
    return ScanToken();
}

template <typename TTok>
bool LexerBase<TTok>::TokenTypeIsEof(TTok tt) const {
    return tt == EofType();
}

// Разбивает исходный текст на строки. Последняя строка добавляется всегда,
// даже если файл заканчивается переводом строки (тогда она пустая).
// Результат используется OutputError для показа проблемной строки.
template <typename TTok>
std::vector<std::string> LexerBase<TTok>::GetLines() const {
    std::vector<std::string> lines;
    size_t start = 0;
    size_t end = code.find('\n');
    while (end != std::string::npos) {
        lines.push_back(code.substr(start, end - start));
        start = end + 1;
        end = code.find('\n', start);
    }
    lines.push_back(code.substr(start));
    return lines;
}

// Явные инстанцирования шаблонов для единственного используемого набора токенов.
// Без них определения шаблонов в .cpp не были бы видны при линковке из других единиц.
template struct TokenT<TokenType>;
template class ILexer<TokenType>;
template class LexerBase<TokenType>;
