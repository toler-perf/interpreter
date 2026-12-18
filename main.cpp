// main.cpp — точка входа демонстрационной программы
#include <chrono>
#include <iostream>
#include <string>
#include "Interpreter.h"
#include "LexUnit.h"
#include "ParseUnit.h"
#include "PrettyPrinter.h"
#include "SemanticCheck.h"

static const char* code = R"(
        print("name: ");
        name = readLine();
        print("age: ");
        age = readInt();
        print("x: ");
        x = readDouble();
        println("Hello, " + name);
        println(age + 1);
        println(x + 0.5)
    )";

// Задачи:
// Интерпретатор командной строки подключение такого же типа как NET10 в PascalABC.net
// Ввод/Вывод. Формат ошибок
// Реализовать функцию ввода в самом интерпретаторе
// в fork PascalABC.net пройтись нейронкой и найти все плагины, проанализировать их интерфейсы
// попробовать сделать пустой плагин (простенький)
// В этом плагине, при его запуске зарегистрировать расширения языка для pascal, связать это расширение только к моему языку
// Сказать что кнопка run в pascal запускала мой интерпретатор. вывод интерпретатора перенаправялть в окно pascal
// Посмотреть как NET10 взаимодействует с оболочкой и реализовать такой же формат
// После сделать такой же ввод
//
//
// В целом должен появится механизм подключения интерпретаторов к PascalABC.net
//
//
// Доп задание:
// Подсказки для языка. Тоже смотреть на NET10
//
//
// Тема:
// Разработка плагина для подключения внешних интерпретаторов в PascalABC.NET

// Разработать плагин для PascalABC.NET, который регистрирует расширение .itr, перехватывает команды Run/Stop для файлов этого расширения,
// запускает внешний C++ интерпретатор как дочерний процесс, перенаправляет его stdout/stderr/stdin в стандартные окна IDE,
// преобразует диагностику в формат RuntimeExceptionInfo и реализует подсказки для объектов языка через IExternalIntelliSenseSession,
// используя механизмы, аналогичные плагину CompileNet10

int main() {
    Lexer lexer(code);
    try {
        Parser parser(&lexer);
        auto root = parser.MainProgram();

        SemanticCheckVisitor checker;
        try {
            root->Visit(checker);
        }
        catch (const SemanticException& e) {
            OutputError("Ошибка семантического анализа", e, lexer.GetLines());
            return 1;
        }

        std::cout << "AST (pretty print):\n";
        PrettyPrinterIndentVisitor pp;
        std::cout << root->Visit(pp) << "\n\n";

        auto start = std::chrono::steady_clock::now();
        ExecutionContext ctx(std::cout, std::cin, checker.GetSymbolTable().GetVarCount());
        root->execute(ctx);
        auto finish = std::chrono::steady_clock::now();

        std::chrono::duration<double, std::milli> elapsed = finish - start;
        std::cout << "Время исполнения: " << elapsed.count() << " мс\n";
    }
    catch (const LexerException& e) {
        OutputError("Ошибка лексического анализа", e, lexer.GetLines());
    }
    catch (const SyntaxException& e) {
        OutputError("Ошибка синтаксического анализа", e, lexer.GetLines());
    }
    catch (const SemanticException& e) {
        OutputError("Ошибка исполнения", e, lexer.GetLines());
    }

    return 0;
}
