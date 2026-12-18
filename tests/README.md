# CLI smoke test

`cli_smoke.itr` — небольшой сценарий для ручной проверки CLI-интерпретатора (арифметика, строки, bool, переменные, if/while, print/println).

## 1. Сборка

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
```

Бинарник: `./build/interpreter`

## 2. Базовый запуск файла

```bash
./build/interpreter tests/cli_smoke.itr
```

## 3. Проверка, что диагностика идёт в stderr, а stdout чистый

```bash
./build/interpreter --error-format=human tests/cli_smoke.itr 1>outputs/out.txt 2>outputs/err.txt
echo "exit:$?"
echo "stderr:"; cat err.txt
echo "stdout:"; cat out.txt
```

Ожидается: `exit:0`, `stderr` пустой, `stdout` содержит вывод программы.

## 4. Проверка режима `--check` (без выполнения)

```bash
./build/interpreter --check tests/cli_smoke.itr
echo "exit:$?"
```

Ожидается: `exit:0` и пустой вывод (программа не выполняется).

## 5. Проверка `-e` и stdin

```bash
./build/interpreter -e 'println(2+2)'
printf 'println(7*3)\n' | ./build/interpreter
```

Ожидается: `4` и `21`.

## 6. Проверка ввода (`readInt/readLine/readDouble`) через pipe

```bash
printf 'Alice\n20\n3.5\n' | ./build/interpreter -e 'name=readLine(); age=readInt(); x=readDouble(); println(name); println(age+1); println(x+0.5)'
```

Ожидается:

```text
Alice
21
4
```

## 7. Проверка формата ошибок

```bash
./build/interpreter --error-format=line -e 'x = ;' 1>outputs/out.txt 2>outputs/err.txt
echo "exit:$?"
cat err.txt
```

Ожидается: `exit:1`, `out.txt` пустой, в `err.txt` строка вида:

```text
<expr>:1:5: Syntax error: ...
```

JSON-формат:

```bash
./build/interpreter --error-format=json -e 'x = ;'
```

Ожидается JSON-объект с полями `file,line,col,stage,message`.
