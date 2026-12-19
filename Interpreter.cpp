// Interpreter.cpp — runtime-утилиты и совместимая обёртка исполнения.
#include "Interpreter.h"
#include <cctype>
#include <cstdint>
#include <iomanip>
#include <sstream>
#include <stdexcept>

std::string ToLowerName(std::string s) {
    for (char& c : s) {
        c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    }
    return s;
}

std::string RuntimeValueToString(const RuntimeValue& value) {
    switch (value.kind) {
        case ValueKind::Int:
            return std::to_string(value.num.i);
        case ValueKind::Double: {
            std::ostringstream oss;
            oss << std::setprecision(15) << value.num.d;
            return oss.str();
        }
        case ValueKind::Bool:
            return value.num.b ? "true" : "false";
        case ValueKind::String:
            return value.s;
    }
    return {};
}

void PrintRuntimeValue(std::ostream& out, const RuntimeValue& value) {
    out << RuntimeValueToString(value);
}

static std::string Trim(const std::string& s) {
    size_t begin = 0;
    while (begin < s.size() && std::isspace(static_cast<unsigned char>(s[begin]))) ++begin;
    size_t end = s.size();
    while (end > begin && std::isspace(static_cast<unsigned char>(s[end - 1]))) --end;
    return s.substr(begin, end - begin);
}

std::string ReadLineValue(std::istream& in, const Position& pos) {
    std::string line;
    if (!std::getline(in, line)) {
        SemanticError("Неожиданный конец ввода при чтении строки", pos);
    }
    if (!line.empty() && line.back() == '\r') line.pop_back();
    return line;
}

int64_t ReadIntValue(std::istream& in, const Position& pos) {
    std::string line = Trim(ReadLineValue(in, pos));
    if (line.empty()) {
        SemanticError("Ожидалось целое число, но получена пустая строка", pos);
    }
    try {
        size_t parsed = 0;
        long long value = std::stoll(line, &parsed);
        if (parsed != line.size()) {
            SemanticError("Ожидалось целое число, но получено: '" + line + "'", pos);
        }
        return static_cast<int64_t>(value);
    } catch (const SemanticException&) {
        throw;
    } catch (const std::exception&) {
        SemanticError("Ожидалось целое число, но получено: '" + line + "'", pos);
    }
}

double ReadDoubleValue(std::istream& in, const Position& pos) {
    std::string line = Trim(ReadLineValue(in, pos));
    if (line.empty()) {
        SemanticError("Ожидалось вещественное число, но получена пустая строка", pos);
    }
    try {
        size_t parsed = 0;
        double value = std::stod(line, &parsed);
        if (parsed != line.size()) {
            SemanticError("Ожидалось вещественное число, но получено: '" + line + "'", pos);
        }
        return value;
    } catch (const SemanticException&) {
        throw;
    } catch (const std::exception&) {
        SemanticError("Ожидалось вещественное число, но получено: '" + line + "'", pos);
    }
}

InterpretVisitor::InterpretVisitor(std::ostream& out, std::istream& in, size_t varCount)
    : Ctx(out, in, varCount) {}

void InterpretVisitor::Execute(StatementNode& root) {
    root.execute(Ctx);
}
