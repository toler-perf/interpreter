// Common.cpp — реализация общих типов и вывода ошибок (см. Common.h).
#include "Common.h"

// Форматирует позицию для сообщений об ошибках.
std::string Position::ToString() const {
    return "Line " + std::to_string(Line) + ", Col " + std::to_string(Col);
}

// Базовое исключение просто сохраняет текст и позицию.
BaseCompilerException::BaseCompilerException(const std::string& msg, const Position& p)
    : Pos(p), Msg(msg) {}

// what() должен возвращать указатель на строку, живущую не меньше, чем само исключение;
// Msg является полем объекта, поэтому c_str() здесь безопасен.
const char* BaseCompilerException::what() const noexcept {
    return Msg.c_str();
}

// Наследники не добавляют поведения — только фиксируют категорию ошибки,
// чтобы в main() можно было поймать нужный тип через catch.
LexerException::LexerException(const std::string& msg, const Position& p)
    : BaseCompilerException(msg, p) {}

SyntaxException::SyntaxException(const std::string& msg, const Position& p)
    : BaseCompilerException(msg, p) {}

SemanticException::SemanticException(const std::string& msg, const Position& p)
    : BaseCompilerException(msg, p) {}

// Функции-помощники бросают соответствующее исключение.
// Это позволяет писать в коде `LexerError(...)` вместо `throw LexerException(...)`.
[[noreturn]] void LexerError(const std::string& message, const Position& pos) {
    throw LexerException(message, pos);
}

[[noreturn]] void SyntaxError(const std::string& message, const Position& pos) {
    throw SyntaxException(message, pos);
}

[[noreturn]] void SemanticError(const std::string& message, const Position& pos) {
    throw SemanticException(message, pos);
}

// Печатает диагностику в человекочитаемом виде:
//
//     y = 10 @
//             ^
//     Ошибка ... Line 1, Col 8: сообщение
//
// Позиции в Position нумеруются с 1, а индексы строк/столбцов в C++ — с 0,
// поэтому здесь выполняется соответствующее вычитание единицы.
void OutputError(const std::string& prefix, const BaseCompilerException& e, const std::vector<std::string>& lines) {
    int lineIdx = e.Pos.Line - 1;
    // Печатаем фрагмент исходника только если позиция попадает в существующую строку.
    if (lineIdx >= 0 && lineIdx < static_cast<int>(lines.size())) {
        std::cout << lines[lineIdx] << "\n";
        // Отступ из (Col - 1) пробелов ставит ^ точно под ошибочный символ.
        std::cout << std::string(e.Pos.Col - 1, ' ') << "^\n";
    }
    std::cout << prefix << " " << e.Pos.ToString() << ": " << e.what() << "\n";
}
