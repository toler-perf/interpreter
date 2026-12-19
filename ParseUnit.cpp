// ParseUnit.cpp — реализация рекурсивного спуска (см. грамматику в ParseUnit.h).
#include "ParseUnit.h"
#include <variant>

Parser::Parser(ILexer<TokenType>* lexer) : ParserBase<TokenType>(lexer) {}

// Разбираем список операторов и требуем, чтобы после него был только EOF.
// Если во входе остались «лишние» токены, Requires бросит SyntaxException.
std::unique_ptr<StatementNode> Parser::MainProgram() {
    auto result = StatementList();
    Requires({TokenType::Eof});
    return result;
}

// Список операторов: как минимум один, далее — сколько угодно пар «; оператор».
// Пустой оператор после последней ';' не допускается (Statement требует токен).
std::unique_ptr<StatementNode> Parser::StatementList() {
    auto stl = std::make_unique<StatementListNode>();
    stl->Add(Statement());
    while (IsMatch({TokenType::Semicolon}))
        stl->Add(Statement());
    return stl;
}

// Разбор одного оператора.
// Сначала проверяем допустимые начала, чтобы выдать ошибку в понятном месте,
// затем выбираем конкретный вид оператора по первому токену.
std::unique_ptr<StatementNode> Parser::Statement() {
    Position pos = CurrentToken().Pos;
    Check({TokenType::Id, TokenType::tkIf, TokenType::tkWhile, TokenType::LBrace});

    // if <условие> then <оператор> [else <оператор>]
    if (IsMatch({TokenType::tkIf})) {
        auto cond = Expr();
        Requires({TokenType::tkThen});
        auto thenstat = Statement();
        std::unique_ptr<StatementNode> elsestat;
        if (IsMatch({TokenType::tkElse}))
            elsestat = Statement();
        return std::make_unique<IfNode>(std::move(cond), std::move(thenstat), std::move(elsestat), pos);
    }

    // while <условие> do <оператор>
    if (IsMatch({TokenType::tkWhile})) {
        auto cond = Expr();
        Requires({TokenType::tkDo});
        auto stat = Statement();
        return std::make_unique<WhileNode>(std::move(cond), std::move(stat), pos);
    }

    // Блок { ... }: позиция блока — позиция открывающей скобки.
    if (IsMatch({TokenType::LBrace})) {
        auto stl = StatementList();
        Requires({TokenType::RBrace});
        stl->Pos = pos;
        return stl;
    }

    // Остались только конструкции, начинающиеся с идентификатора:
    // присваивание `id = expr` или вызов процедуры `id(args)`.
    auto id = Ident();
    if (IsMatch({TokenType::Assign})) {
        auto ex = Expr();
        return std::make_unique<AssignNode>(std::move(id), std::move(ex), pos);
    }

    if (IsMatch({TokenType::LPar})) {
        auto exlst = ExprList();
        Requires({TokenType::RPar});
        return std::make_unique<ProcCallNode>(std::move(id), std::move(exlst), pos);
    }

    // Идентификатор есть, но за ним не следует ни '=', ни '('.
    ExpectedError({TokenType::Assign, TokenType::LPar});
}

// Аргументы вызова: ноль или более выражений через запятую.
// Пустой список допустим (например, readLine()).
std::unique_ptr<ExprListNode> Parser::ExprList() {
    auto lst = std::make_unique<ExprListNode>();
    if (At({TokenType::RPar})) {
        return lst;
    }
    lst->Add(Expr());
    while (IsMatch({TokenType::Comma}))
        lst->Add(Expr());
    return lst;
}

// Идентификатор обязателен. Значение токена Id хранится как std::string.
std::unique_ptr<IdNode> Parser::Ident() {
    auto id = Requires({TokenType::Id});
    return std::make_unique<IdNode>(std::get<std::string>(id.Value), id.Pos);
}

// Самый низкий приоритет — сравнения. Они левоассоциативны,
// поэтому накапливаем результат в цикле.
// Позиция бинарного узла берётся у левого операнда.
std::unique_ptr<ExprNode> Parser::Expr() {
    auto ex = Comp();
    while (At({TokenType::Greater, TokenType::GreaterEqual, TokenType::Less,
               TokenType::LessEqual, TokenType::Equal, TokenType::NotEqual})) {
        auto op = NextLexem();
        auto right = Comp();
        Position pos = ex->Pos;
        ex = std::make_unique<BinOpNode>(std::move(ex), std::move(right),
                                         std::get<std::string>(op.Value), pos);
    }
    return ex;
}

// Сложение, вычитание и логическое ИЛИ — приоритет выше, чем у сравнений.
std::unique_ptr<ExprNode> Parser::Comp() {
    auto ex = Term();
    while (At({TokenType::Plus, TokenType::Minus, TokenType::tkOr})) {
        auto op = NextLexem();
        auto right = Term();
        Position pos = ex->Pos;
        ex = std::make_unique<BinOpNode>(std::move(ex), std::move(right),
                                         std::get<std::string>(op.Value), pos);
    }
    return ex;
}

// Умножение, деление и логическое И — самый высокий приоритет среди бинарных.
std::unique_ptr<ExprNode> Parser::Term() {
    auto ex = Factor();
    while (At({TokenType::Multiply, TokenType::Divide, TokenType::tkAnd})) {
        auto op = NextLexem();
        auto right = Factor();
        Position pos = ex->Pos;
        ex = std::make_unique<BinOpNode>(std::move(ex), std::move(right),
                                         std::get<std::string>(op.Value), pos);
    }
    return ex;
}

// Первичные выражения (атомы):
//   * целый литерал;
//   * вещественный литерал;
//   * выражение в скобках;
//   * имя переменной;
//   * вызов функции `имя(аргументы)`.
std::unique_ptr<ExprNode> Parser::Factor() {
    Position pos = CurrentToken().Pos;

    if (At({TokenType::Int})) {
        auto tok = NextLexem();
        return std::make_unique<IntNode>(std::get<int64_t>(tok.Value), pos);
    }

    if (At({TokenType::DoubleLiteral})) {
        auto tok = NextLexem();
        return std::make_unique<DoubleNode>(std::get<double>(tok.Value), pos);
    }

    if (IsMatch({TokenType::tkTrue})) {
        return std::make_unique<BoolNode>(true, pos);
    }
    if (IsMatch({TokenType::tkFalse})) {
        return std::make_unique<BoolNode>(false, pos);
    }
    if (At({TokenType::StringLiteral})) {
        auto tok = NextLexem();
        return std::make_unique<StringNode>(std::get<std::string>(tok.Value), pos);
    }

    // Скобки не создают отдельного узла — приоритет уже учтён структурой дерева.
    if (IsMatch({TokenType::LPar})) {
        auto ex = Expr();
        Requires({TokenType::RPar});
        return ex;
    }

    // Имя: либо переменная, либо вызов функции.
    if (At({TokenType::Id})) {
        auto id = Ident();
        if (IsMatch({TokenType::LPar})) {
            auto exlst = ExprList();
            Requires({TokenType::RPar});
            return std::make_unique<FuncCallNode>(std::move(id), std::move(exlst), pos);
        }
        return id;
    }

    // Ни один вариант не подошёл — сообщаем, что ожидалось.
    SyntaxError("Ожидалось INT, DOUBLE, STRING, BOOL, ( или id, но найдено " +
                    TokenTypeToString(PeekToken().Typ),
                PeekToken().Pos);
}
