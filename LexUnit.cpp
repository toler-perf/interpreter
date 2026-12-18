// LexUnit.cpp — реализация лексера учебного языка (см. LexUnit.h).
#include "LexUnit.h"

// Пытается прочитать двухсимвольный оператор.
// Например, для '+': если следующий символ '=', получим AssignPlus (+=),
// иначе — обычный Plus (+).
TokenT<TokenType> Lexer::OneOrTwo(char next, TokenType two, TokenType one) {
    if (IsMatch(next)) {
        return MakeToken(two);
    }
    return MakeToken(one);
}

// Идентификатор может оказаться ключевым словом — проверяем по таблице.
TokenT<TokenType> Lexer::ScanIdentifier() {
    std::string identifier = ReadIdentifier();
    auto it = Keywords.find(identifier);
    TokenType tt = (it != Keywords.end()) ? it->second : TokenType::Id;
    return MakeToken(tt);
}

// Строковый литерал: ReadString возвращает текст вместе с кавычками,
// а в значение токена кладём только содержимое без них.
TokenT<TokenType> Lexer::ScanString() {
    std::string strWithQuotes = ReadString('"');
    // Аналог strWithQuotes[1:^1] в PascalABC (удаляем первую и последнюю кавычки)
    std::string inner = strWithQuotes.length() >= 2 ? strWithQuotes.substr(1, strWithQuotes.length() - 2) : "";
    return MakeToken(TokenType::StringLiteral, inner);
}

// Число с точкой трактуем как double, иначе — как int.
// std::stoi/stod могут бросить исключения при переполнении или неверном формате,
// поэтому они преобразуются в понятные лексические ошибки с позицией.
TokenT<TokenType> Lexer::ScanNumber() {
    std::string numberStr = ReadNumber();
    if (numberStr.find('.') != std::string::npos) {
        double val = std::stod(numberStr);
        return MakeToken(TokenType::DoubleLiteral, val);
    } else {
        try {
            int n = std::stoi(numberStr);
            return MakeToken(TokenType::Int, n);
        } catch (const std::out_of_range&) {
            LexerError("Слишком большое целое число", tokenPos);
        } catch (const std::invalid_argument&) {
            LexerError("Неверный формат числа", tokenPos);
        }
    }
    return MakeToken(TokenType::Int, 0); // Недостижимый код
}

// Распознавание одиночных символов и операторов.
// Сначала проверяется таблица SingleChar, затем — операторы,
// которые могут состоять из одного или двух символов.
TokenT<TokenType> Lexer::ScanSymbol() {
    char c = NextChar();
    auto it = SingleChar.find(c);
    if (it != SingleChar.end()) {
        return MakeToken(it->second);
    }

    switch (c) {
        // Арифметика и составное присваивание
        case '+': return OneOrTwo('=', TokenType::AssignPlus, TokenType::Plus);
        case '-': return OneOrTwo('=', TokenType::AssignMinus, TokenType::Minus);
        case '*': return OneOrTwo('=', TokenType::AssignMult, TokenType::Multiply);
        case '/': return OneOrTwo('=', TokenType::AssignDiv, TokenType::Divide);
        // Логическое отрицание и сравнение
        case '!': return OneOrTwo('=', TokenType::NotEqual, TokenType::tkNot);
        // '=' — это либо сравнение (==), либо присваивание (=)
        case '=': return OneOrTwo('=', TokenType::Equal, TokenType::Assign);
        // Сравнения
        case '>': return OneOrTwo('=', TokenType::GreaterEqual, TokenType::Greater);
        case '<': return OneOrTwo('=', TokenType::LessEqual, TokenType::Less);
        // Логические операции записываются только парами
        case '&':
            if (IsMatch('&')) return MakeToken(TokenType::tkAnd);
            else LexerError("Ожидается &&", tokenPos);
            break;
        case '|':
            if (IsMatch('|')) return MakeToken(TokenType::tkOr);
            else LexerError("Ожидается ||", tokenPos);
            break;
        default:
            LexerError("Неизвестный символ: " + std::string(1, c), tokenPos);
            break;
    }
    return MakeToken(TokenType::Eof);  // Недостижимый код
}

// В отличие от базовой версии, пропускает не только пробелы,
// но и строчные комментарии // до конца строки.
// Цикл нужен, потому что после комментария может идти ещё пробел и ещё комментарий.
void Lexer::SkipTrivia() {
    while (true) {
        SkipWhitespace();
        if (PeekChar() == '/' && PeekNextChar() == '/') {
            ReadWhile([](char c) { return c != '\n'; });
        } else {
            break;
        }
    }
}

TokenType Lexer::EofType() const {
    return TokenType::Eof;
}

// По первому символу определяем категорию токена и делегируем
// соответствующему методу. Всё остальное считаем символом-оператором.
TokenT<TokenType> Lexer::ScanToken() {
    char c = PeekChar();
    if (IsDigit(c)) {
        return ScanNumber();
    } else if (IsIdentStart(c)) {
        return ScanIdentifier();
    } else if (c == '"') {
        return ScanString();
    } else {
        return ScanSymbol();
    }
}

// Инициализация таблиц. Ключевые слова чувствительны к регистру:
// True/False — с большой буквы, if/while/then/else/do — с маленькой.
Lexer::Lexer(const std::string& code) : LexerBase<TokenType>(code) {
    Keywords = {
        {"True", TokenType::tkTrue},
        {"False", TokenType::tkFalse},
        {"if", TokenType::tkIf},
        {"then", TokenType::tkThen},
        {"else", TokenType::tkElse},
        {"while", TokenType::tkWhile},
        {"do", TokenType::tkDo}
    };
    SingleChar = {
        {',', TokenType::Comma},
        {'(', TokenType::LPar},
        {')', TokenType::RPar},
        {'{', TokenType::LBrace},
        {'}', TokenType::RBrace},
        {';', TokenType::Semicolon},
        {':', TokenType::Colon},
        {'.', TokenType::Dot}
    };
}
