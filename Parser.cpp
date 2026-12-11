#include "Parser.h"
#include <iostream>
#include <stdexcept>
using namespace std;

Parser::Parser(const vector<Token> &tokens)
{
    this->tokens = tokens;
    pos = 0;
}

const Token &Parser::current()
{
    static const Token eof = {
        TokenType::EndOfFile, "", 0, 0};

    return pos < tokens.size() ? tokens[pos] : eof;
}

const Token &Parser::peek()
{
    static const Token eof = {
        TokenType::EndOfFile, "", 0, 0};

    return pos + 1 < tokens.size() ? tokens[pos + 1] : eof;
}

bool Parser::isAtEnd()
{
    return current().type == TokenType::EndOfFile;
}

bool Parser::check(const string &lexeme)
{
    return !isAtEnd() && current().lexeme == lexeme;
}

bool Parser::checkType(TokenType type)
{
    return !isAtEnd() && current().type == type;
}

bool Parser::match(const string &lexeme)
{
    if (!check(lexeme))
        return false;

    advance();
    return true;
}

void Parser::advance()
{
    if (!isAtEnd())
        pos++;
}

void Parser::consume(const string &lexeme)
{
    if (!match(lexeme))
        error("Expected '" + lexeme + "'");
}

Token Parser::consumeType(TokenType type, const string &message)
{
    if (!checkType(type))
        error(message);

    Token tok = current();
    advance();
    return tok;
}

void Parser::record(const string &name, size_t start)
{
    rules.push_back({name, start, pos});
}

void Parser::error(const string &message)
{
    throw runtime_error(
        "Line " + to_string(current().line) +
        ", Column " + to_string(current().column) +
        ": " + message);
}

void Parser::synchronize()
{
    while (!isAtEnd() && !check(";") && !check("}"))
        advance();

    if (check(";"))
        advance();
}

bool Parser::parse()
{
    pos = 0;
    rules.clear();
    errors.clear();
    programAST = make_unique<ProgramNode>();

    parseProgram();

    return errors.empty();
}

ProgramNode *Parser::getAST() const
{
    return programAST.get();
}

void Parser::parseProgram()
{
    size_t start = pos;

    while (!isAtEnd())
    {
        size_t oldPos = pos;

        try
        {
            auto stmt = parseStatement();
            if (stmt)
                programAST->statements.push_back(move(stmt));
        }
        catch (const exception &e)
        {
            errors.push_back(e.what());
            synchronize();
        }

        if (pos == oldPos && !isAtEnd())
            advance();
    }

    record("program", start);
}

unique_ptr<StmtNode> Parser::parseStatement()
{
    size_t start = pos;
    int line = current().line;
    int col = current().column;
    string rule;
    unique_ptr<StmtNode> stmt;

    if (match("let"))
    {
        stmt = parseLetStatement(line, col);
        rule = "let_stmt";
    }
    else if (match("if"))
    {
        stmt = parseIfStatement(line, col);
        rule = "if_stmt";
    }
    else if (match("while"))
    {
        stmt = parseWhileStatement(line, col);
        rule = "while_stmt";
    }
    else if (match("print"))
    {
        stmt = parsePrintStatement(line, col);
        rule = "print_stmt";
    }
    else if (match("read"))
    {
        stmt = parseReadStatement(line, col);
        rule = "read_stmt";
    }
    else if (match("func"))
    {
        stmt = parseFuncStatement(line, col);
        rule = "func_stmt";
    }
    else if (match("return"))
    {
        stmt = parseReturnStatement(line, col);
        rule = "return_stmt";
    }
    else if (match("{"))
    {
        return parseBlockStatement(start, line, col);
    }
    else if (checkType(TokenType::Identifier) &&
             peek().lexeme == "=")
    {
        stmt = parseAssignStatement();
        rule = "assign_stmt";
    }
    else
    {
        stmt = parseExprStatement();
        rule = "expr_stmt";
    }

    record(rule, start);
    return stmt;
}

unique_ptr<StmtNode> Parser::parseLetStatement(int line, int col)
{
    auto node = make_unique<LetStmt>();
    node->line = line;
    node->column = col;

    if (match("int"))
    {
        node->declaredType = DataType::Int;
    }
    else if (match("float"))
    {
        node->declaredType = DataType::Float;
    }

    Token idTok = consumeType(TokenType::Identifier, "Expected variable name");
    node->name = idTok.lexeme;
    node->nameLine = idTok.line;
    node->nameColumn = idTok.column;

    if (match("="))
        node->initializer = parseExpression();

    consume(";");
    return node;
}

unique_ptr<StmtNode> Parser::parseAssignStatement()
{
    auto node = make_unique<AssignStmt>();
    Token idTok = consumeType(TokenType::Identifier, "Expected variable name");
    node->line = idTok.line;
    node->column = idTok.column;
    node->name = idTok.lexeme;
    node->nameLine = idTok.line;
    node->nameColumn = idTok.column;

    consume("=");
    node->value = parseExpression();
    consume(";");
    return node;
}

unique_ptr<StmtNode> Parser::parseIfStatement(int line, int col)
{
    auto node = make_unique<IfStmt>();
    node->line = line;
    node->column = col;

    consume("(");
    node->condition = parseExpression();
    consume(")");

    node->thenBranch = parseStatement();

    if (match("else"))
        node->elseBranch = parseStatement();

    return node;
}

unique_ptr<StmtNode> Parser::parseWhileStatement(int line, int col)
{
    auto node = make_unique<WhileStmt>();
    node->line = line;
    node->column = col;

    consume("(");
    node->condition = parseExpression();
    consume(")");

    node->body = parseStatement();
    return node;
}

unique_ptr<StmtNode> Parser::parsePrintStatement(int line, int col)
{
    auto node = make_unique<PrintStmt>();
    node->line = line;
    node->column = col;

    consume("(");
    node->expression = parseExpression();
    consume(")");
    consume(";");
    return node;
}

unique_ptr<StmtNode> Parser::parseReadStatement(int line, int col)
{
    auto node = make_unique<ReadStmt>();
    node->line = line;
    node->column = col;

    consume("(");
    Token idTok = consumeType(TokenType::Identifier, "Expected variable name");
    node->varName = idTok.lexeme;
    node->varLine = idTok.line;
    node->varColumn = idTok.column;
    consume(")");
    consume(";");
    return node;
}

unique_ptr<BlockStmt> Parser::parseBlockStatement(size_t start, int line, int col)
{
    auto block = make_unique<BlockStmt>();
    block->line = line;
    block->column = col;

    while (!check("}") && !isAtEnd())
    {
        size_t oldPos = pos;

        try
        {
            auto stmt = parseStatement();
            if (stmt)
                block->statements.push_back(move(stmt));
        }
        catch (const exception &e)
        {
            errors.push_back(e.what());
            synchronize();
        }

        if (pos == oldPos && !isAtEnd() && !check("}"))
            advance();
    }

    consume("}");
    record("block_stmt", start);
    return block;
}

unique_ptr<StmtNode> Parser::parseFuncStatement(int line, int col)
{
    auto node = make_unique<FuncStmt>();
    node->line = line;
    node->column = col;

    Token nameTok = consumeType(TokenType::Identifier, "Expected function name");
    node->name = nameTok.lexeme;
    node->nameLine = nameTok.line;
    node->nameColumn = nameTok.column;

    consume("(");

    if (!check(")"))
    {
        Token p = consumeType(TokenType::Identifier, "Expected parameter");
        node->params.push_back({p.lexeme, p.line, p.column, nullptr});

        while (match(","))
        {
            Token nextP = consumeType(TokenType::Identifier, "Expected parameter");
            node->params.push_back({nextP.lexeme, nextP.line, nextP.column, nullptr});
        }
    }

    consume(")");

    size_t blockStart = pos;
    int blockLine = current().line;
    int blockCol = current().column;
    consume("{");
    node->body = parseBlockStatement(blockStart, blockLine, blockCol);
    return node;
}

unique_ptr<StmtNode> Parser::parseReturnStatement(int line, int col)
{
    auto node = make_unique<ReturnStmt>();
    node->line = line;
    node->column = col;

    if (!check(";"))
        node->expression = parseExpression();

    consume(";");
    return node;
}

unique_ptr<StmtNode> Parser::parseExprStatement()
{
    auto node = make_unique<ExprStmt>();
    node->line = current().line;
    node->column = current().column;
    node->expression = parseExpression();
    consume(";");
    return node;
}

// Expression rules

unique_ptr<ExprNode> Parser::parseExpression()
{
    size_t start = pos;
    auto expr = parseOrExpression();
    record("expression", start);
    return expr;
}

unique_ptr<ExprNode> Parser::parseOrExpression()
{
    size_t start = pos;
    auto left = parseAndExpression();

    while (check("||"))
    {
        Token opTok = current();
        advance();
        auto right = parseAndExpression();
        left = make_unique<BinaryExpr>(opTok.lexeme, move(left), move(right), opTok.line, opTok.column);
    }

    record("or_expr", start);
    return left;
}

unique_ptr<ExprNode> Parser::parseAndExpression()
{
    size_t start = pos;
    auto left = parseEqualityExpression();

    while (check("&&"))
    {
        Token opTok = current();
        advance();
        auto right = parseEqualityExpression();
        left = make_unique<BinaryExpr>(opTok.lexeme, move(left), move(right), opTok.line, opTok.column);
    }

    record("and_expr", start);
    return left;
}

unique_ptr<ExprNode> Parser::parseEqualityExpression()
{
    size_t start = pos;
    auto left = parseRelationalExpression();

    while (check("==") || check("!="))
    {
        Token opTok = current();
        advance();
        auto right = parseRelationalExpression();
        left = make_unique<BinaryExpr>(opTok.lexeme, move(left), move(right), opTok.line, opTok.column);
    }

    record("equality_expr", start);
    return left;
}

unique_ptr<ExprNode> Parser::parseRelationalExpression()
{
    size_t start = pos;
    auto left = parseAddExpression();

    while (check("<") || check(">") || check("<=") || check(">="))
    {
        Token opTok = current();
        advance();
        auto right = parseAddExpression();
        left = make_unique<BinaryExpr>(opTok.lexeme, move(left), move(right), opTok.line, opTok.column);
    }

    record("relational_expr", start);
    return left;
}

unique_ptr<ExprNode> Parser::parseAddExpression()
{
    size_t start = pos;
    auto left = parseMulExpression();

    while (check("+") || check("-"))
    {
        Token opTok = current();
        advance();
        auto right = parseMulExpression();
        left = make_unique<BinaryExpr>(opTok.lexeme, move(left), move(right), opTok.line, opTok.column);
    }

    record("add_expr", start);
    return left;
}

unique_ptr<ExprNode> Parser::parseMulExpression()
{
    size_t start = pos;
    auto left = parseUnaryExpression();

    while (check("*") || check("/") || check("%"))
    {
        Token opTok = current();
        advance();
        auto right = parseUnaryExpression();
        left = make_unique<BinaryExpr>(opTok.lexeme, move(left), move(right), opTok.line, opTok.column);
    }

    record("mul_expr", start);
    return left;
}

unique_ptr<ExprNode> Parser::parseUnaryExpression()
{
    size_t start = pos;
    unique_ptr<ExprNode> expr;

    if (check("-") || check("!"))
    {
        Token opTok = current();
        advance();
        auto operand = parseUnaryExpression();
        expr = make_unique<UnaryExpr>(opTok.lexeme, move(operand), opTok.line, opTok.column);
    }
    else
    {
        expr = parsePostfixExpression();
    }

    record("unary_expr", start);
    return expr;
}

unique_ptr<ExprNode> Parser::parsePostfixExpression()
{
    size_t start = pos;
    auto expr = parsePrimaryExpression();

    while (check("("))
    {
        advance();
        vector<unique_ptr<ExprNode>> args;

        if (!check(")"))
        {
            args.push_back(parseExpression());

            while (match(","))
                args.push_back(parseExpression());
        }

        consume(")");
        expr = make_unique<CallExpr>(move(expr), move(args), expr->line, expr->column);
    }

    record("postfix_expr", start);
    return expr;
}

unique_ptr<ExprNode> Parser::parsePrimaryExpression()
{
    size_t start = pos;
    unique_ptr<ExprNode> expr;

    if (checkType(TokenType::IntegerLiteral))
    {
        Token tok = current();
        advance();
        expr = make_unique<IntLiteralExpr>(stoi(tok.lexeme), tok.line, tok.column);
    }
    else if (checkType(TokenType::FloatLiteral))
    {
        Token tok = current();
        advance();
        expr = make_unique<FloatLiteralExpr>(stof(tok.lexeme), tok.lexeme, tok.line, tok.column);
    }
    else if (checkType(TokenType::Identifier))
    {
        Token tok = current();
        advance();
        expr = make_unique<IdentifierExpr>(tok.lexeme, tok.line, tok.column);
    }
    else if (match("("))
    {
        expr = parseExpression();
        consume(")");
    }
    else
    {
        error("Expected number, identifier, or '('");
    }

    record("primary_expr", start);
    return expr;
}

// Output

void Parser::printRules() const
{
    cout << "\nMatched Rules and Token Sequences:\n";

    for (const RuleMatch &rule : rules)
    {
        cout << "\nRule: " << rule.name << "\nTokens: ";

        for (size_t i = rule.start; i < rule.end && i < tokens.size(); i++)
        {
            cout << tokens[i].lexeme;

            if (i + 1 < rule.end)
                cout << " ";
        }

        cout << endl;
    }
}

void Parser::printErrors() const
{
    cout << "\nSyntax Errors:\n";

    for (const string &err : errors)
        cout << err << endl;
}