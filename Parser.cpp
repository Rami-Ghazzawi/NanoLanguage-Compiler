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

void Parser::consumeType(TokenType type, const string &message)
{
    if (!checkType(type))
        error(message);

    advance();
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

    parseProgram();

    return errors.empty();
}

void Parser::parseProgram()
{
    size_t start = pos;

    while (!isAtEnd())
    {
        size_t oldPos = pos;

        try
        {
            parseStatement();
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

void Parser::parseStatement()
{
    size_t start = pos;
    string rule;

    if (match("let"))
    {
        parseLetStatement();
        rule = "let_stmt";
    }
    else if (match("if"))
    {
        parseIfStatement();
        rule = "if_stmt";
    }
    else if (match("while"))
    {
        parseWhileStatement();
        rule = "while_stmt";
    }
    else if (match("print"))
    {
        parsePrintStatement();
        rule = "print_stmt";
    }
    else if (match("read"))
    {
        parseReadStatement();
        rule = "read_stmt";
    }
    else if (match("func"))
    {
        parseFuncStatement();
        rule = "func_stmt";
    }
    else if (match("return"))
    {
        parseReturnStatement();
        rule = "return_stmt";
    }
    else if (match("{"))
    {
        parseBlockStatement(start);
        return;
    }
    else if (checkType(TokenType::Identifier) &&
             peek().lexeme == "=")
    {
        parseAssignStatement();
        rule = "assign_stmt";
    }
    else
    {
        parseExprStatement();
        rule = "expr_stmt";
    }

    record(rule, start);
}

void Parser::parseLetStatement()
{
    if (match("int") || match("float"))
    {
        // Optional type
    }

    consumeType(TokenType::Identifier, "Expected variable name");

    if (match("="))
        parseExpression();

    consume(";");
}

void Parser::parseAssignStatement()
{
    consumeType(TokenType::Identifier, "Expected variable name");
    consume("=");
    parseExpression();
    consume(";");
}

void Parser::parseIfStatement()
{
    consume("(");
    parseExpression();
    consume(")");

    parseStatement();

    if (match("else"))
        parseStatement();
}

void Parser::parseWhileStatement()
{
    consume("(");
    parseExpression();
    consume(")");

    parseStatement();
}

void Parser::parsePrintStatement()
{
    consume("(");
    parseExpression();
    consume(")");
    consume(";");
}

void Parser::parseReadStatement()
{
    consume("(");
    consumeType(TokenType::Identifier, "Expected variable name");
    consume(")");
    consume(";");
}

void Parser::parseBlockStatement(size_t start)
{
    while (!check("}") && !isAtEnd())
    {
        size_t oldPos = pos;

        try
        {
            parseStatement();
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
}

void Parser::parseFuncStatement()
{
    consumeType(TokenType::Identifier, "Expected function name");
    consume("(");

    if (!check(")"))
    {
        consumeType(TokenType::Identifier, "Expected parameter");

        while (match(","))
            consumeType(TokenType::Identifier, "Expected parameter");
    }

    consume(")");

    size_t blockStart = pos;
    consume("{");
    parseBlockStatement(blockStart);
}

void Parser::parseReturnStatement()
{
    if (!check(";"))
        parseExpression();

    consume(";");
}

void Parser::parseExprStatement()
{
    parseExpression();
    consume(";");
}

// Expression rules

void Parser::parseExpression()
{
    size_t start = pos;

    parseOrExpression();

    record("expression", start);
}

void Parser::parseOrExpression()
{
    size_t start = pos;

    parseAndExpression();

    while (match("||"))
        parseAndExpression();

    record("or_expr", start);
}

void Parser::parseAndExpression()
{
    size_t start = pos;

    parseEqualityExpression();

    while (match("&&"))
        parseEqualityExpression();

    record("and_expr", start);
}

void Parser::parseEqualityExpression()
{
    size_t start = pos;

    parseRelationalExpression();

    while (match("==") || match("!="))
        parseRelationalExpression();

    record("equality_expr", start);
}

void Parser::parseRelationalExpression()
{
    size_t start = pos;

    parseAddExpression();

    while (match("<") || match(">") ||
           match("<=") || match(">="))
        parseAddExpression();

    record("relational_expr", start);
}

void Parser::parseAddExpression()
{
    size_t start = pos;

    parseMulExpression();

    while (match("+") || match("-"))
        parseMulExpression();

    record("add_expr", start);
}

void Parser::parseMulExpression()
{
    size_t start = pos;

    parseUnaryExpression();

    while (match("*") || match("/") || match("%"))
        parseUnaryExpression();

    record("mul_expr", start);
}

void Parser::parseUnaryExpression()
{
    size_t start = pos;

    if (match("-") || match("!"))
        parseUnaryExpression();
    else
        parsePostfixExpression();

    record("unary_expr", start);
}

void Parser::parsePostfixExpression()
{
    size_t start = pos;

    parsePrimaryExpression();

    while (match("("))
    {
        if (!check(")"))
        {
            parseExpression();

            while (match(","))
                parseExpression();
        }

        consume(")");
    }

    record("postfix_expr", start);
}

void Parser::parsePrimaryExpression()
{
    size_t start = pos;

    if (checkType(TokenType::IntegerLiteral) ||
        checkType(TokenType::FloatLiteral) ||
        checkType(TokenType::Identifier))
    {
        advance();
    }
    else if (match("("))
    {
        parseExpression();
        consume(")");
    }
    else
    {
        error("Expected number, identifier, or '('");
    }

    record("primary_expr", start);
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