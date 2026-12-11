#ifndef PARSER_H
#define PARSER_H

#include "Token.h"
#include "AST.h"
#include <vector>
#include <string>
#include <memory>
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
    std::unique_ptr<ProgramNode> programAST;

    const Token &current();
    const Token &peek();
    bool isAtEnd();

    bool check(const std::string &lexeme);
    bool checkType(TokenType type);
    bool match(const std::string &lexeme);
    void advance();

    void consume(const std::string &lexeme);
    Token consumeType(TokenType type, const std::string &message);

    void record(const std::string &name, size_t start);
    void error(const std::string &message);
    void synchronize();

    void parseProgram();
    std::unique_ptr<StmtNode> parseStatement();

    std::unique_ptr<StmtNode> parseLetStatement(int line, int col);
    std::unique_ptr<StmtNode> parseAssignStatement();
    std::unique_ptr<StmtNode> parseIfStatement(int line, int col);
    std::unique_ptr<StmtNode> parseWhileStatement(int line, int col);
    std::unique_ptr<StmtNode> parsePrintStatement(int line, int col);
    std::unique_ptr<StmtNode> parseReadStatement(int line, int col);
    std::unique_ptr<BlockStmt> parseBlockStatement(size_t start, int line, int col);
    std::unique_ptr<StmtNode> parseFuncStatement(int line, int col);
    std::unique_ptr<StmtNode> parseReturnStatement(int line, int col);
    std::unique_ptr<StmtNode> parseExprStatement();

    std::unique_ptr<ExprNode> parseExpression();
    std::unique_ptr<ExprNode> parseOrExpression();
    std::unique_ptr<ExprNode> parseAndExpression();
    std::unique_ptr<ExprNode> parseEqualityExpression();
    std::unique_ptr<ExprNode> parseRelationalExpression();
    std::unique_ptr<ExprNode> parseAddExpression();
    std::unique_ptr<ExprNode> parseMulExpression();
    std::unique_ptr<ExprNode> parseUnaryExpression();
    std::unique_ptr<ExprNode> parsePostfixExpression();
    std::unique_ptr<ExprNode> parsePrimaryExpression();

public:
    Parser(const std::vector<Token> &tokens);

    bool parse();

    ProgramNode *getAST() const;

    void printRules() const;
    void printErrors() const;
};

#endif