// main.cpp — точка входа CLI-интерпретатора.
//
// Режимы:
//   Iterpreter26 <file.itr>                 выполнить файл
//   Iterpreter26 -e "<code>"                выполнить строку кода
//   Iterpreter26                            читать программу из stdin
//   Iterpreter26 -                          читать программу из stdin
//
// Опции:
//   --ast                 вывести AST (в stdout) перед выполнением
//   --time                вывести время исполнения в stderr
//   --check               только проверить (lex/syntax/semantic), не выполнять
//   --error-format=FMT    формат диагностики: human (по умолчанию), line, json
//   -h, --help            справка
//   --version             версия
//
// Коды возврата:
//   0 — успешно
//   1 — ошибка лексики/синтаксиса/семантики/исполнения
//   2 — ошибка использования CLI (аргументы/файл/ввод)

#include <chrono>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include "Interpreter.h"
#include "LexUnit.h"
#include "ParseUnit.h"
#include "PrettyPrinter.h"
#include "SemanticCheck.h"

namespace {

constexpr const char* kVersion = "0.1.0";

struct Options {
    bool showAst = false;
    bool showTime = false;
    bool checkOnly = false;
    bool showHelp = false;
    bool showVersion = false;
    bool fromExpr = false;
    bool fromStdin = false;
    ErrorFormat errorFormat = ErrorFormat::Human;
    std::string input;    // путь к файлу или код (для -e)
    std::string filename; // имя для диагностики
};

void PrintUsage(std::ostream& out) {
    out << "Usage:\n"
        << "  interpreter [options] <file>\n"
        << "  interpreter [options] -e \"<code>\"\n"
        << "  interpreter [options]              (read program from stdin)\n\n"
        << "Options:\n"
        << "  --ast                 Print AST before execution\n"
        << "  --time                Print execution time to stderr\n"
        << "  --check               Check program (lex/syntax/semantic) without executing\n"
        << "  --error-format=FMT    Diagnostic format: human, line, json (default: human)\n"
        << "  -e <code>             Execute code from command line argument\n"
        << "  -h, --help            Show this help\n"
        << "  --version             Show version\n\n"
        << "Exit codes:\n"
        << "  0  success\n"
        << "  1  lexical/syntax/semantic/runtime error\n"
        << "  2  invalid usage or I/O error\n";
}

bool ParseErrorFormat(const std::string& value, ErrorFormat& out) {
    if (value == "human") { out = ErrorFormat::Human; return true; }
    if (value == "line" || value == "text") { out = ErrorFormat::Line; return true; }
    if (value == "json") { out = ErrorFormat::Json; return true; }
    return false;
}

bool ParseArgs(int argc, char** argv, Options& opt, std::string& error) {
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "-h" || arg == "--help") {
            opt.showHelp = true;
        } else if (arg == "--version") {
            opt.showVersion = true;
        } else if (arg == "--ast") {
            opt.showAst = true;
        } else if (arg == "--time") {
            opt.showTime = true;
        } else if (arg == "--check") {
            opt.checkOnly = true;
        } else if (arg.rfind("--error-format=", 0) == 0) {
            std::string value = arg.substr(std::string("--error-format=").size());
            if (!ParseErrorFormat(value, opt.errorFormat)) {
                error = "unknown error format: " + value + " (expected: human, line, json)";
                return false;
            }
        } else if (arg == "--error-format") {
            if (i + 1 >= argc) {
                error = "option --error-format requires a value";
                return false;
            }
            std::string value = argv[++i];
            if (!ParseErrorFormat(value, opt.errorFormat)) {
                error = "unknown error format: " + value + " (expected: human, line, json)";
                return false;
            }
        } else if (arg == "-e") {
            if (opt.fromExpr || !opt.input.empty() || opt.fromStdin) {
                error = "multiple input sources specified";
                return false;
            }
            if (i + 1 >= argc) {
                error = "option -e requires a code argument";
                return false;
            }
            opt.fromExpr = true;
            opt.input = argv[++i];
            opt.filename = "<expr>";
        } else if (arg == "-") {
            if (opt.fromExpr || !opt.input.empty() || opt.fromStdin) {
                error = "multiple input sources specified";
                return false;
            }
            opt.fromStdin = true;
            opt.filename = "<stdin>";
        } else if (!arg.empty() && arg[0] == '-') {
            error = "unknown option: " + arg;
            return false;
        } else {
            if (opt.fromExpr || !opt.input.empty() || opt.fromStdin) {
                error = "multiple input sources specified";
                return false;
            }
            opt.input = arg;
            opt.filename = arg;
        }
    }

    if (!opt.fromExpr && opt.input.empty() && !opt.showHelp && !opt.showVersion) {
        opt.fromStdin = true;
        opt.filename = "<stdin>";
    }
    return true;
}

std::string ReadStream(std::istream& in) {
    std::ostringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

bool ReadFile(const std::string& path, std::string& out, std::string& error) {
    std::ifstream f(path, std::ios::binary);
    if (!f) {
        error = "cannot open file: " + path;
        return false;
    }
    out = ReadStream(f);
    return true;
}

int RunSource(const std::string& source, const Options& opt) {
    Lexer lexer(source);
    try {
        Parser parser(&lexer);
        auto root = parser.MainProgram();

        SemanticCheckVisitor checker;
        try {
            root->Visit(checker);
        } catch (const SemanticException& e) {
            OutputError("Semantic error", e, lexer.GetLines(), std::cerr, opt.filename, opt.errorFormat);
            return 1;
        }

        if (opt.showAst) {
            PrettyPrinterIndentVisitor pp;
            std::cout << root->Visit(pp) << std::endl;
        }

        if (opt.checkOnly) {
            return 0;
        }

        auto start = std::chrono::steady_clock::now();
        ExecutionContext ctx(std::cout, std::cin, checker.GetSymbolTable().GetVarCount());
        root->execute(ctx);
        auto finish = std::chrono::steady_clock::now();

        if (opt.showTime) {
            std::chrono::duration<double, std::milli> elapsed = finish - start;
            std::cerr << "Execution time: " << elapsed.count() << " ms\n";
        }

        return 0;
    } catch (const LexerException& e) {
        OutputError("Lexical error", e, lexer.GetLines(), std::cerr, opt.filename, opt.errorFormat);
    } catch (const SyntaxException& e) {
        OutputError("Syntax error", e, lexer.GetLines(), std::cerr, opt.filename, opt.errorFormat);
    } catch (const SemanticException& e) {
        OutputError("Runtime error", e, lexer.GetLines(), std::cerr, opt.filename, opt.errorFormat);
    }
    return 1;
}

} // namespace

int main(int argc, char** argv) {
    std::ios_base::sync_with_stdio(false);
    std::cin.tie(nullptr);

    Options opt;
    std::string argError;
    if (!ParseArgs(argc, argv, opt, argError)) {
        std::cerr << "Error: " << argError << "\n\n";
        PrintUsage(std::cerr);
        return 2;
    }

    if (opt.showHelp) {
        PrintUsage(std::cout);
        return 0;
    }

    if (opt.showVersion) {
        std::cout << "interpreter " << kVersion << "\n";
        return 0;
    }

    std::string source;
    if (opt.fromExpr) {
        source = opt.input;
    } else if (opt.fromStdin) {
        source = ReadStream(std::cin);
    } else {
        std::string fileError;
        if (!ReadFile(opt.input, source, fileError)) {
            std::cerr << "Error: " << fileError << "\n";
            return 2;
        }
    }

    return RunSource(source, opt);
}
