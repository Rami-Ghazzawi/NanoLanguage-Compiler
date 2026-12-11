#ifndef SEMANTIC_ANALYZER_H
#define SEMANTIC_ANALYZER_H

#include "AST.h"
#include "SymbolTable.h"
#include <string>
#include <vector>

class SemanticAnalyzer
{
private:
    SymbolTable symbolTable;
    std::vector<std::string> errors;

    bool inFunction = false;
    Symbol *currentFunction = nullptr;
    bool currentFuncHasValueReturn = false;
    DataType currentFuncInferredReturn = DataType::Void;
    int currentLocalOffset = 0;
    int globalVarCounter = 0;
    int blockCounter = 0;

    void reportError(int line, int column, const std::string &message);
    bool isAssignable(DataType target, DataType value) const;

    void registerTopLevelFunctions(ProgramNode *program);

    void analyzeStmt(StmtNode *stmt);
    void analyzeBlock(BlockStmt *block, bool createNewScope);
    void analyzeLet(LetStmt *stmt);
    void analyzeAssign(AssignStmt *stmt);
    void analyzeIf(IfStmt *stmt);
    void analyzeWhile(WhileStmt *stmt);
    void analyzePrint(PrintStmt *stmt);
    void analyzeRead(ReadStmt *stmt);
    void analyzeFunc(FuncStmt *stmt);
    void analyzeReturn(ReturnStmt *stmt);

    DataType analyzeExpr(ExprNode *expr);

public:
    bool analyze(ProgramNode *program);

    const SymbolTable &getSymbolTable() const;
    const std::vector<std::string> &getErrors() const;
    void printErrors() const;
};

#endif