#ifndef CODE_GENERATOR_H
#define CODE_GENERATOR_H

#include "AST.h"
#include "SymbolTable.h"
#include <sstream>
#include <string>
#include <unordered_map>
#include <vector>

class CodeGenerator
{
private:
    std::ostringstream dataSection;
    std::ostringstream textSection;

    int labelCounter = 0;
    int floatLiteralCounter = 0;
    bool needFloatZero = false;
    std::unordered_map<std::string, std::string> floatLiterals;
    std::string currentFuncEpilogue;
    DataType currentFuncReturnType = DataType::Void;

    std::string newLabel(const std::string &prefix);
    std::string getFloatLiteralLabel(const std::string &rawValue);

    void emitData(const std::string &line);
    void emit(const std::string &instruction);
    void emitLabel(const std::string &label);

    void emitLoadVar(const Symbol *sym);
    void emitStoreVar(const Symbol *sym);
    void emitIntToFloat(const std::string &intReg, const std::string &floatReg);
    void emitFloatToBool();

    void generateStmt(StmtNode *stmt);
    void generateBlock(BlockStmt *block);
    void generateLet(LetStmt *stmt);
    void generateAssign(AssignStmt *stmt);
    void generateIf(IfStmt *stmt);
    void generateWhile(WhileStmt *stmt);
    void generatePrint(PrintStmt *stmt);
    void generateRead(ReadStmt *stmt);
    void generateFunc(FuncStmt *stmt);
    void generateReturn(ReturnStmt *stmt);

    void generateExpr(ExprNode *expr);
    void generateBinary(BinaryExpr *expr);
    void generateUnary(UnaryExpr *expr);
    void generateCall(CallExpr *expr);

public:
    bool generate(ProgramNode *program,
                  const SymbolTable &symTable,
                  const std::string &outputFilename = "output.asm");
};

#endif