# Интерпретатор языка .itr

Консольный интерпретатор на C++20 для [курсовой работы по интеграции с PascalABC.NET](docs/TOPIC-COURSE-PROJECT.md). Он выполняет программы из файла, аргумента командной строки или стандартного ввода. Режим проверки и диагностика в JSON позволяют редактору находить ошибки без запуска программы.

## Быстрый старт

Понадобятся CMake 3.20 или новее и компилятор с поддержкой C++20. Сторонних библиотек нет. Выполняйте команды из корня репозитория.

### Linux, Bash

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
./build/interpreter -e 'println(2 + 3 * 4)'
```

### Windows, PowerShell и генератор Visual Studio

```powershell
cmake -S . -B build
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
.\build\Release\interpreter.exe -e 'println(2 + 3 * 4)'
```

Последняя команда выводит `14`. Для генераторов с одной конфигурацией исполняемый файл находится непосредственно в `build/`.

## Пример программы

Программа читает число и вычисляет сумму целых чисел от 1 до него. Если ввести `5`, она выведет `15`.

```text
n = readInt();
sum = 0;
while n > 0 do {
    sum = sum + n;
    n = n - 1
};
println(sum)
```

Сохраните пример в файле `sum.itr` в кодировке UTF-8. В Bash его можно проверить и запустить так.

```bash
./build/interpreter --check sum.itr
printf '5\n' | ./build/interpreter sum.itr
```

## Документация

- [Язык .itr](docs/LANGUAGE.md) — типы, операторы, условия, циклы и встроенные функции.
- [Командная строка и интеграция с IDE](docs/CLI.md) — параметры, потоки, JSON и коды завершения.
- [Тестирование](tests/README.md) — автоматические проверки и ручные сценарии с ожидаемыми результатами.

## Как выполняется программа

| Этап | Реализация | Результат |
| --- | --- | --- |
| Запуск | [main.cpp](main.cpp) | Чтение параметров и исходного текста |
| Лексический анализ | [LexUnit.cpp](LexUnit.cpp), [LexUnitBase.cpp](LexUnitBase.cpp) | Токены с позициями в тексте |
| Синтаксический анализ | [ParseUnit.cpp](ParseUnit.cpp), [ASTNodes.h](ASTNodes.h) | Абстрактное синтаксическое дерево (AST) |
| Семантический анализ | [SemanticCheck.cpp](SemanticCheck.cpp), [CalcTypes.cpp](CalcTypes.cpp), [SymbolTable.cpp](SymbolTable.cpp) | Проверка типов и инициализации, назначение индексов переменным |
| Исполнение | [ASTNodes.cpp](ASTNodes.cpp), [Interpreter.cpp](Interpreter.cpp) | Вычисление выражений, выполнение операторов и ввод-вывод |

После семантического анализа `--ast` печатает представление дерева через [PrettyPrinter](PrettyPrinter.cpp), а `--check` завершает работу до исполнения. Формирование диагностических сообщений для всех этапов сосредоточено в [Common.cpp](Common.cpp).
