// SymbolTable.h — таблица символов для семантической проверки.
//
// Аналог одноимённого модуля из Ver1-3_SemanticCheck. Для каждого имени
// хранится его вид (переменная / функция / процедура), тип значения
// и типы формальных параметров. Переменные при первом присваивании
// добавляются в таблицу автоматически (как и в Паскаль-версии).
#pragma once
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

enum class SemanticType {
    IntType,
    DoubleType,
    BoolType,
    StringType,
    ObjectType,
    BadType,
    NoType
};

enum class SymbolKind {
    VarName,
    FuncName,
    ProcName
};

// Читаемое название типа — используется в сообщениях об ошибках.
std::string SemanticTypeToString(SemanticType type);

// Имена встроенных функций/процедур пишутся в нижнем регистре.
// Интерпретатор тоже приводит имена вызовов к нижнему регистру,
// поэтому семантическая проверка делает то же самое.
std::string NormalizeCallName(const std::string& name);

struct SymbolInfo {
    std::string Name;
    SymbolKind Kind = SymbolKind::VarName;
    SemanticType Type = SemanticType::BadType;  // для функций — тип возвращаемого значения
    std::vector<SemanticType> Params;   // для функций/процедур — типы параметров
    bool Variadic = false;              // true: последний тип параметра повторяется
    int VarIndex = -1;

    SymbolInfo() = default;
    SymbolInfo(std::string name, SymbolKind kind, SemanticType type);
    SymbolInfo(std::string name, SymbolKind kind,
               std::vector<SemanticType> params, SemanticType type,
               bool variadic = false);
};

class SymbolTable {
public:
    SymbolTable();

    bool Contains(const std::string& name) const;
    const SymbolInfo* Find(const std::string& name) const;
    SymbolInfo* Find(const std::string& name);

    void Add(SymbolInfo info);
    void DeclareVariable(const std::string& name, SemanticType type);
    size_t GetVarCount() const { return static_cast<size_t>(NextVarIndex); }

private:
    void InitStandardFunctions();

    std::unordered_map<std::string, SymbolInfo> Data;
    int NextVarIndex = 0;
};
