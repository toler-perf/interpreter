// Interpreter.h — контекст исполнения AST и утилиты рантайма.
#pragma once
#include "ASTNodes.h"
#include <iostream>
#include <istream>
#include <ostream>
#include <string>
#include <vector>

struct ExecutionContext {
    std::vector<RuntimeValue> Vars;
    std::ostream& Out;
    std::istream& In;

    explicit ExecutionContext(std::ostream& out = std::cout, std::istream& in = std::cin, size_t varCount = 0)
        : Vars(varCount, RuntimeValue::MakeInt(0)), Out(out), In(in) {}
};

std::string ToLowerName(std::string s);
void PrintRuntimeValue(std::ostream& out, const RuntimeValue& value);
std::string RuntimeValueToString(const RuntimeValue& value);

std::string ReadLineValue(std::istream& in, const Position& pos = {});
int64_t ReadIntValue(std::istream& in, const Position& pos = {});
double ReadDoubleValue(std::istream& in, const Position& pos = {});

class InterpretVisitor {
public:
    explicit InterpretVisitor(std::ostream& out = std::cout, std::istream& in = std::cin, size_t varCount = 0);
    void Execute(StatementNode& root);

private:
    ExecutionContext Ctx;
};
