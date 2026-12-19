// LexUnitBase.h — обобщённая (шаблонная) основа лексера.
//
// Идея разделения:
//   * LexerBase<TTok> реализует всю «механику» посимвольного чтения:
//     продвижение по тексту, учёт строк/столбцов, чтение чисел/идентификаторов/строк,
//     пропуск пробелов и комментариев;
//   * конкретный язык (см. LexUnit.h) лишь задаёт перечисление токенов TTok
//     и реализует ScanToken() — распознавание одного токена.
//
// Благодаря шаблону один и тот же базовый лексер можно переиспользовать
// для разных наборов токенов.
#pragma once
#include "Common.h"
#include <string>
#include <vector>
#include <variant>
#include <functional>

// Один токен: тип, позиция в исходнике и необязательное значение.
// Value хранится в std::variant, потому что литералы бывают разных типов:
//   * std::string — идентификаторы, строки, текст операторов;
//   * int64_t     — целочисленные литералы;
//   * double      — вещественные литералы.
template <typename TTok>
struct TokenT {
    TTok Typ;                                        // Тип токена (enum конкретного языка)
    Position Pos;                                    // Где токен начинается
    std::variant<std::string, int64_t, double> Value;    // Полезная нагрузка токена

    // Конструктор по умолчанию нужен парсеру: curToken создаётся до первого чтения.
    TokenT();

    TokenT(TTok typ, Position pos, std::variant<std::string, int64_t, double> value);

    TokenT(TTok typ, Position pos, const std::string& value);

    TokenT(TTok typ, Position pos, int64_t value);

    TokenT(TTok typ, Position pos, double value);
};

// Интерфейс лексера, от которого зависит парсер.
// Парсеру не важно, как именно устроен лексер, — важны только эти три операции.
template <typename TTok>
class ILexer {
public:
    virtual ~ILexer();
    // Исходный текст, разбитый на строки (нужно для вывода ошибок).
    virtual std::vector<std::string> GetLines() const = 0;
    // Возвращает следующий токен и сдвигает позицию чтения вперёд.
    virtual TokenT<TTok> NextToken() = 0;
    // Проверяет, является ли тип токена признаком конца файла.
    virtual bool TokenTypeIsEof(TTok tt) const = 0;
};

// Базовая реализация лексера: хранит текст и курсор, предоставляет
// низкоуровневые операции чтения. Наследник должен реализовать ScanToken() и EofType().
template <typename TTok>
class LexerBase : public ILexer<TTok> {
protected:
    std::string code;          // Весь исходный текст
    int line = 1;              // Текущая строка (с 1)
    int column = 1;            // Текущий столбец (с 1)
    size_t cur = 0;            // Индекс текущего символа в code
    size_t tokenStart = 0;     // Индекс начала текущего токена
    Position tokenPos;         // Позиция начала текущего токена

    // --- Работа с позицией и курсором ---

    Position CurrentPosition() const;
    bool IsAtEnd() const;
    // Возвращает подстроку исходника, занятую текущим токеном.
    std::string GetTokenText() const;

    // Запоминает начало нового токена (индекс и позицию).
    void StartToken();

    // Читает символы, пока выполняется предикат pred.
    void ReadWhile(const std::function<bool(char)>& pred);

    // Пропускает пробельные символы.
    void SkipWhitespace();

    // Пропускает «мусор» между токенами: в базовой версии — только пробелы.
    // Виртуальный метод: конкретный язык может добавить свои виды комментариев.
    virtual void SkipTrivia();

    // Возвращает текущий символ и сдвигает курсор на один символ.
    char NextChar();

    // Если следующий символ равен expected, «съедает» его и возвращает true.
    bool IsMatch(char expected);

    // Текущий символ без продвижения ('\0' в конце текста).
    char PeekChar() const;
    // Следующий за текущим символ без продвижения.
    char PeekNextChar() const;

    // --- Распознавание составных частей токенов ---

    virtual bool IsDigit(char c) const;

    virtual bool IsIdentStart(char c) const;

    virtual bool IsIdentPart(char c) const;

    // Хук для языков, где у чисел есть суффиксы (например, 10L).
    virtual void ReadNumberSuffix();

    // Читает целое или вещественное число и возвращает его текст.
    std::string ReadNumber();

    // Читает идентификатор и возвращает его текст.
    std::string ReadIdentifier();

    // Читает строковый литерал вместе с кавычками; quoteChar задаёт вид кавычки.
    std::string ReadString(char quoteChar = '"');

    // --- Точки расширения для конкретного языка ---

    // Тип токена, обозначающего конец файла.
    virtual TTok EofType() const = 0;
    // Распознаёт и возвращает один токен (вызывается после пропуска trivia).
    virtual TokenT<TTok> ScanToken() = 0;

    // Фабрики токенов: автоматически подставляют tokenPos и текст токена.
    TokenT<TTok> MakeToken(TTok tt);

    TokenT<TTok> MakeToken(TTok tt, const std::string& value);

    TokenT<TTok> MakeToken(TTok tt, int64_t value);

    TokenT<TTok> MakeToken(TTok tt, double value);

public:
    explicit LexerBase(const std::string& code);

    // Главная точка входа: пропускает trivia, затем читает один токен.
    TokenT<TTok> NextToken() override;

    bool TokenTypeIsEof(TTok tt) const override;

    std::vector<std::string> GetLines() const override;
};
