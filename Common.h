// Common.h — общие для всех стадий интерпретатора типы и обработка ошибок.
//
// Содержит:
//   * Position                — позиция во входном тексте (строка/столбец);
//   * иерархию исключений     — LexerException, SyntaxException, SemanticException;
//   * функции-помощники       — LexerError / SyntaxError / SemanticError;
//   * OutputError             — вывод ошибки с фрагментом исходника и указателем.
//
// Все стадии (лексер, парсер, семантика) сообщают об ошибках через исключения.
// Благодаря этому основной код не загромождён проверками кодов возврата:
// ошибка сразу «всплывает» до main(), где и обрабатывается.
#pragma once
#include <cstdint>
#include <iostream>
#include <string>
#include <vector>
#include <exception>

enum class ValueKind : uint8_t {
    Int,
    Double,
    Bool,
    String
};

struct RuntimeValue {
    ValueKind kind = ValueKind::Int;
    union {
        int64_t i;
        double d;
        bool b;
    } num;
    std::string s;

    RuntimeValue() : kind(ValueKind::Int) { num.i = 0; }

    static RuntimeValue MakeInt(int64_t v) {
        RuntimeValue r;
        r.kind = ValueKind::Int;
        r.num.i = v;
        return r;
    }
    static RuntimeValue MakeDouble(double v) {
        RuntimeValue r;
        r.kind = ValueKind::Double;
        r.num.d = v;
        return r;
    }
    static RuntimeValue MakeBool(bool v) {
        RuntimeValue r;
        r.kind = ValueKind::Bool;
        r.num.b = v;
        return r;
    }
    static RuntimeValue MakeString(std::string v) {
        RuntimeValue r;
        r.kind = ValueKind::String;
        r.num.i = 0;
        r.s = std::move(v);
        return r;
    }

    bool IsInt() const { return kind == ValueKind::Int; }
    bool IsDouble() const { return kind == ValueKind::Double; }
    bool IsBool() const { return kind == ValueKind::Bool; }
    bool IsString() const { return kind == ValueKind::String; }
    bool IsNumeric() const { return kind == ValueKind::Int || kind == ValueKind::Double; }

    double AsDouble() const {
        return kind == ValueKind::Double ? num.d : static_cast<double>(num.i);
    }
    int64_t AsInt() const {
        return kind == ValueKind::Int ? num.i : static_cast<int64_t>(num.d);
    }
};

// Позиция символа в исходном коде.
// Line и Col нумеруются с единицы. Col измеряется в кодовых единицах UTF-16.
struct Position {
    int Line;
    int Col;

    // Возвращает читаемое представление вида "Line 3, Col 7".
    std::string ToString() const;
};

// Базовое исключение компилятора: хранит сообщение и позицию, где произошла ошибка.
// Наследники различаются только смыслом ошибки (лексика/синтаксис/семантика).
class BaseCompilerException : public std::exception {
public:
    Position Pos;      // Где именно произошла ошибка
    std::string Msg;   // Текст сообщения для пользователя

    BaseCompilerException(const std::string& msg, const Position& p);

    // std::exception::what() возвращает текст сообщения.
    const char* what() const noexcept override;
};

// Ошибка на этапе лексического анализа (неизвестный символ, незакрытая строка и т.п.).
class LexerException : public BaseCompilerException {
public:
    LexerException(const std::string& msg, const Position& p);
};

// Ошибка на этапе синтаксического анализа (неожиданный токен и т.п.).
class SyntaxException : public BaseCompilerException {
public:
    SyntaxException(const std::string& msg, const Position& p);
};

// Ошибка на этапе семантического анализа (несовпадение типов, неизвестное имя и т.п.).
class SemanticException : public BaseCompilerException {
public:
    SemanticException(const std::string& msg, const Position& p);
};

// Удобные функции-«бросатели» ошибок.
// [[noreturn]] подсказывает компилятору, что управление после вызова не вернётся,
// поэтому не нужно писать фиктивный return после вызова.
[[noreturn]] void LexerError(const std::string& message, const Position& pos);

[[noreturn]] void SyntaxError(const std::string& message, const Position& pos);

[[noreturn]] void SemanticError(const std::string& message, const Position& pos);

// Формат вывода диагностики.
// Human — человекочитаемый (строка исходника + каретка).
// Line  — стабильный однострочный формат: file:line:col: stage: message
// Json  — один JSON-объект (удобно для интеграции с IDE).
enum class ErrorFormat {
    Human,
    Line,
    Json
};

// Печатает ошибку диагностики.
// По умолчанию пишет в stderr, чтобы stdout оставался каналом вывода программы.
void OutputError(const std::string& prefix, const BaseCompilerException& e,
                 const std::vector<std::string>& lines, std::ostream& out = std::cerr,
                 const std::string& filename = "",
                 ErrorFormat format = ErrorFormat::Human);
