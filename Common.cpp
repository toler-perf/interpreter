// Common.cpp — реализация общих типов и вывода ошибок (см. Common.h).
#include "Common.h"
#include <cstdio>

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

static std::string JsonEscape(const std::string& s) {
    std::string out;
    out.reserve(s.size() + 8);
    for (unsigned char c : s) {
        switch (c) {
            case '\\': out += "\\\\"; break;
            case '"': out += "\\\""; break;
            case '\n': out += "\\n"; break;
            case '\r': out += "\\r"; break;
            case '\t': out += "\\t"; break;
            default:
                if (c < 0x20) {
                    char buf[7];
                    std::snprintf(buf, sizeof(buf), "\\u%04x", static_cast<unsigned>(c));
                    out += buf;
                } else {
                    out += static_cast<char>(c);
                }
                break;
        }
    }
    return out;
}

// Печатает диагностику. Формат зависит от параметра format.
// Human: строка исходника + каретка + сообщение.
// Line:  file:line:col: stage: message
// Json:  {"file":"...","line":N,"col":N,"stage":"...","message":"..."}
void OutputError(const std::string& prefix, const BaseCompilerException& e,
                 const std::vector<std::string>& lines, std::ostream& out,
                 const std::string& filename, ErrorFormat format) {
    const std::string file = filename.empty() ? "<input>" : filename;

    if (format == ErrorFormat::Json) {
        out << "{\"file\":\"" << JsonEscape(file) << "\""
            << ",\"line\":" << e.Pos.Line
            << ",\"col\":" << e.Pos.Col
            << ",\"stage\":\"" << JsonEscape(prefix) << "\""
            << ",\"message\":\"" << JsonEscape(e.what()) << "\""
            << "}\n";
        return;
    }

    if (format == ErrorFormat::Line) {
        out << file << ":" << e.Pos.Line << ":" << e.Pos.Col << ": "
            << prefix << ": " << e.what() << "\n";
        return;
    }

    int lineIdx = e.Pos.Line - 1;
    // Печатаем фрагмент исходника только если позиция попадает в существующую строку.
    if (lineIdx >= 0 && lineIdx < static_cast<int>(lines.size())) {
        out << lines[lineIdx] << "\n";
        // Отступ из (Col - 1) пробелов ставит ^ точно под ошибочный символ.
        if (e.Pos.Col > 0) {
            out << std::string(static_cast<size_t>(e.Pos.Col - 1), ' ') << "^\n";
        }
    }
    if (!filename.empty()) {
        out << filename << ":";
    }
    out << prefix << " " << e.Pos.ToString() << ": " << e.what() << "\n";
}
