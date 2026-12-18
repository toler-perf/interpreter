# Сборочный скрипт проекта interpreter.
#
# Проект — учебный интерпретатор: лексер, рекурсивный парсер,
# AST и pretty printer. Внешних зависимостей нет, достаточно C++20.
cmake_minimum_required(VERSION 4.3)
project(interpreter)

# Используем C++20 (нужны std::variant, std::make_unique и т.п.).
set(CMAKE_CXX_STANDARD 20)

# Все исходники перечислены явно, чтобы проект собирался без glob-шаблонов.
add_executable(interpreter main.cpp
        Common.cpp
        Common.h
        LexUnitBase.cpp
        LexUnitBase.h
        ParseUnitBase.cpp
        ParseUnitBase.h
        LexUnit.cpp
        LexUnit.h
        ASTNodes.cpp
        ParseUnit.cpp
        PrettyPrinter.cpp
        AutoVisitor.cpp
        AutoVisitor.h
        SymbolTable.cpp
        SymbolTable.h
        CalcTypes.cpp
        CalcTypes.h
        SemanticCheck.cpp
        SemanticCheck.h
        Interpreter.cpp)

include(GNUInstallDirs)
install(TARGETS interpreter RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
