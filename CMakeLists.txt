cmake_minimum_required(VERSION 3.20)
project(interpreter LANGUAGES CXX)

add_executable(interpreter
    main.cpp
    ASTNodes.cpp      ASTNodes.h
    AutoVisitor.cpp   AutoVisitor.h
    CalcTypes.cpp     CalcTypes.h
    Common.cpp        Common.h
    Interpreter.cpp   Interpreter.h
    LexUnit.cpp       LexUnit.h
    LexUnitBase.cpp   LexUnitBase.h
    ParseUnit.cpp     ParseUnit.h
    ParseUnitBase.cpp ParseUnitBase.h
    PrettyPrinter.cpp PrettyPrinter.h
    SemanticCheck.cpp SemanticCheck.h
    SymbolTable.cpp   SymbolTable.h
)
target_compile_features(interpreter PRIVATE cxx_std_20)

include(GNUInstallDirs)
install(TARGETS interpreter RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})

include(CTest)
if(BUILD_TESTING)
    add_test(NAME cli_regressions COMMAND "${CMAKE_COMMAND}"
        "-DINTERPRETER=$<TARGET_FILE:interpreter>"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/regressions.cmake")
endif()
