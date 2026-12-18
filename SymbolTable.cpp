// SymbolTable.cpp — реализация таблицы символов (см. SymbolTable.h).
#include "SymbolTable.h"

#include <algorithm>
#include <cctype>

std::string SemanticTypeToString(SemanticType type) {
    switch (type) {
        case SemanticType::IntType:    return "int";
        case SemanticType::DoubleType: return "double";
        case SemanticType::BoolType:   return "bool";
        case SemanticType::StringType: return "string";
        case SemanticType::ObjectType: return "object";
        case SemanticType::BadType:    return "<неизвестный тип>";
        case SemanticType::NoType:     return "<нет значения>";
    }
    return "<неизвестный тип>";
}

std::string NormalizeCallName(const std::string& name) {
    std::string result = name;
    std::transform(result.begin(), result.end(), result.begin(), [](unsigned char c) {
        return static_cast<char>(std::tolower(c));
    });
    return result;
}

SymbolInfo::SymbolInfo(std::string name, SymbolKind kind, SemanticType type)
    : Name(std::move(name)), Kind(kind), Type(type) {}

SymbolInfo::SymbolInfo(std::string name, SymbolKind kind,
                       std::vector<SemanticType> params, SemanticType type,
                       bool variadic)
    : Name(std::move(name)), Kind(kind), Type(type),
      Params(std::move(params)), Variadic(variadic) {}

SymbolTable::SymbolTable() {
    InitStandardFunctions();
}

bool SymbolTable::Contains(const std::string& name) const {
    return Data.find(name) != Data.end();
}

const SymbolInfo* SymbolTable::Find(const std::string& name) const {
    auto it = Data.find(name);
    return it == Data.end() ? nullptr : &it->second;
}

SymbolInfo* SymbolTable::Find(const std::string& name) {
    auto it = Data.find(name);
    return it == Data.end() ? nullptr : &it->second;
}

void SymbolTable::Add(SymbolInfo info) {
    Data[info.Name] = std::move(info);
}

void SymbolTable::DeclareVariable(const std::string& name, SemanticType type) {
    SymbolInfo info(name, SymbolKind::VarName, type);
    info.VarIndex = NextVarIndex++;
    Add(std::move(info));
}

// Встроенные имена совпадают с таблицей из Паскаль-версии:
// sqrt(double) -> double, print/println — процедуры.
// print/println в интерпретаторе принимают один или более аргументов,
// поэтому в таблице они помечены как вариадические с числовым параметром.
void SymbolTable::InitStandardFunctions() {
    Add(SymbolInfo("sqrt", SymbolKind::FuncName, {SemanticType::DoubleType},
                   SemanticType::DoubleType));
    // print/println принимают любые типы (int/double/bool/string).
    Add(SymbolInfo("print", SymbolKind::ProcName, {SemanticType::ObjectType},
                   SemanticType::NoType, true));
    Add(SymbolInfo("println", SymbolKind::ProcName, {SemanticType::ObjectType},
                   SemanticType::NoType, true));

    // Функции ввода: читают значение из stdin.
    Add(SymbolInfo("readline", SymbolKind::FuncName, {}, SemanticType::StringType));
    Add(SymbolInfo("readint", SymbolKind::FuncName, {}, SemanticType::IntType));
    Add(SymbolInfo("readdouble", SymbolKind::FuncName, {}, SemanticType::DoubleType));
}
