# Проверка интерпретатора

Выполните [сборку](../README.md) и запускайте команды из корня репозитория. Примеры ниже рассчитаны на Bash.

## Автоматические проверки

```bash
ctest --test-dir build --output-on-failure
```

Тест `cli_regressions` запускает [набор сценариев](regressions.cmake) и сверяет коды завершения, вывод и поля JSON. Он проверяет инициализацию переменных в ветвлениях и циклах, диапазоны литералов, целочисленную арифметику и позиции ошибок в UTF-8. Если CTest не находит тестов, проверьте, что при настройке CMake включён `BUILD_TESTING` (включён по умолчанию).

## Запуск файла и проверка потоков

[cli_smoke.itr](cli_smoke.itr) читает одно целое число, выводит его, затем выполняет арифметические операции и цикл. Для проверки используем число `42`.

```bash
mkdir -p outputs
printf '42\n' | ./build/interpreter tests/cli_smoke.itr >outputs/out.txt 2>outputs/err.txt
echo "$?"
cat outputs/out.txt
cat outputs/err.txt
```

Ожидается код `0` и пустой файл `outputs/err.txt`. Содержимое `outputs/out.txt` включает пустую строку после второй тройки.

```text
42
14
3
3

15.5
15
```

Проверка без исполнения завершается с кодом `0`, не запрашивает число и ничего не выводит.

```bash
./build/interpreter --check tests/cli_smoke.itr
```

## Программа и данные через stdin

В первом случае через стандартный ввод передаётся код программы. Во втором случае код передаётся через `-e`, а стандартный ввод используется для данных.

```bash
printf 'println(7*3)\n' | ./build/interpreter
printf 'Alice\n20\n3.5\n' | ./build/interpreter -e 'name=readLine(); age=readInt(); x=readDouble(); println(name); println(age+1); println(x+0.5)'
```

Первая команда выводит `21`. Вторая выводит `Alice`, `21` и `4` на отдельных строках.

## Ошибка синтаксиса

```bash
mkdir -p outputs
./build/interpreter --error-format=line -e 'x = ;' >outputs/out.txt 2>outputs/err.txt
echo "$?"
cat outputs/err.txt
```

Ожидается код `1`. Файл `outputs/out.txt` пуст, а строка в `outputs/err.txt` начинается с `<expr>:1:5: Syntax error:`. Для проверки машинного формата см. [пример JSON](../docs/CLI.md).
