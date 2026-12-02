
#ifndef PARSER_H
#define PARSER_H

#include "Token.h"
#include <vector>
#include <string>
#include <cstddef>

class Parser
{
private:
    struct RuleMatch
    {
        std::string name;
        size_t start;
        size_t end;
    };

    std::vector<Token> tokens;
    size_t pos;

    std::vector<RuleMatch> rules;
    std::vector<std::string> errors;

    const Token &current();
    const Token &peek();
    bool isAtEnd();

    bool check(const std::string &lexeme);
    bool checkType(TokenType type);
    bool match(const std::string &lexeme);
    void advance();

    void consume(const std::string &lexeme);
    void consumeType(TokenType type, const std::string &message);

    void record(const std::string &name, size_t start);
    void error(const std::string &message);
    void synchronize();

    void parseProgram();
    void parseStatement();

    void parseLetStatement();
    void parseAssignStatement();
    void parseIfStatement();
    void parseWhileStatement();
    void parsePrintStatement();
    void parseReadStatement();
    void parseBlockStatement(size_t start);
    void parseFuncStatement();
    void parseReturnStatement();
    void parseExprStatement();

    void parseExpression();
    void parseOrExpression();
    void parseAndExpression();
    void parseEqualityExpression();
    void parseRelationalExpression();
    void parseAddExpression();
    void parseMulExpression();
    void parseUnaryExpression();
    void parsePostfixExpression();
    void parsePrimaryExpression();

public:
    Parser(const std::vector<Token> &tokens);

    bool parse();

    void printRules() const;
    void printErrors() const;
};

#endif