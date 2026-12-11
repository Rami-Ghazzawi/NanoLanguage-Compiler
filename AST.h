#ifndef AST_H
#define AST_H

#include "SymbolTable.h"
#include <memory>
#include <string>
#include <vector>

struct ExprNode
{
    int line = 0;
    int column = 0;
    DataType evalType = DataType::Unknown;

    virtual ~ExprNode() = default;
};

struct IntLiteralExpr : ExprNode
{
    int value;
    IntLiteralExpr(int val, int l, int c) : value(val)
    {
        line = l;
        column = c;
        evalType = DataType::Int;
    }
};

struct FloatLiteralExpr : ExprNode
{
    float value;
    std::string rawLexeme;
    FloatLiteralExpr(float val, const std::string &raw, int l, int c)
        : value(val), rawLexeme(raw)
    {
        line = l;
        column = c;
        evalType = DataType::Float;
    }
};

struct IdentifierExpr : ExprNode
{
    std::string name;
    Symbol *resolvedSymbol = nullptr;

    IdentifierExpr(const std::string &n, int l, int c) : name(n)
    {
        line = l;
        column = c;
    }
};

struct UnaryExpr : ExprNode
{
    std::string op;
    std::unique_ptr<ExprNode> operand;

    UnaryExpr(const std::string &o, std::unique_ptr<ExprNode> expr, int l, int c)
        : op(o), operand(std::move(expr))
    {
        line = l;
        column = c;
    }
};

struct BinaryExpr : ExprNode
{
    std::string op;
    std::unique_ptr<ExprNode> left;
    std::unique_ptr<ExprNode> right;

    BinaryExpr(const std::string &o,
               std::unique_ptr<ExprNode> lhs,
               std::unique_ptr<ExprNode> rhs,
               int l, int c)
        : op(o), left(std::move(lhs)), right(std::move(rhs))
    {
        line = l;
        column = c;
    }
};

struct CallExpr : ExprNode
{
    std::unique_ptr<ExprNode> callee;
    std::vector<std::unique_ptr<ExprNode>> arguments;
    Symbol *resolvedFunc = nullptr;

    CallExpr(std::unique_ptr<ExprNode> cExpr,
             std::vector<std::unique_ptr<ExprNode>> args,
             int l, int c)
        : callee(std::move(cExpr)), arguments(std::move(args))
    {
        line = l;
        column = c;
    }
};

struct StmtNode
{
    int line = 0;
    int column = 0;
    virtual ~StmtNode() = default;
};

struct BlockStmt : StmtNode
{
    std::vector<std::unique_ptr<StmtNode>> statements;
};

struct LetStmt : StmtNode
{
    DataType declaredType = DataType::Unknown;
    std::string name;
    int nameLine = 0;
    int nameColumn = 0;
    std::unique_ptr<ExprNode> initializer;
    Symbol *resolvedSymbol = nullptr;
};

struct AssignStmt : StmtNode
{
    std::string name;
    int nameLine = 0;
    int nameColumn = 0;
    std::unique_ptr<ExprNode> value;
    Symbol *resolvedSymbol = nullptr;
};

struct IfStmt : StmtNode
{
    std::unique_ptr<ExprNode> condition;
    std::unique_ptr<StmtNode> thenBranch;
    std::unique_ptr<StmtNode> elseBranch;
};

struct WhileStmt : StmtNode
{
    std::unique_ptr<ExprNode> condition;
    std::unique_ptr<StmtNode> body;
};

struct PrintStmt : StmtNode
{
    std::unique_ptr<ExprNode> expression;
};

struct ReadStmt : StmtNode
{
    std::string varName;
    int varLine = 0;
    int varColumn = 0;
    Symbol *resolvedSymbol = nullptr;
};

struct ParamInfo
{
    std::string name;
    int line;
    int column;
    Symbol *resolvedSymbol = nullptr;
};

struct FuncStmt : StmtNode
{
    std::string name;
    int nameLine = 0;
    int nameColumn = 0;
    std::vector<ParamInfo> params;
    std::unique_ptr<BlockStmt> body;
    Symbol *resolvedSymbol = nullptr;
};

struct ReturnStmt : StmtNode
{
    std::unique_ptr<ExprNode> expression;
};

struct ExprStmt : StmtNode
{
    std::unique_ptr<ExprNode> expression;
};

struct ProgramNode
{
    std::vector<std::unique_ptr<StmtNode>> statements;
};

#endif
