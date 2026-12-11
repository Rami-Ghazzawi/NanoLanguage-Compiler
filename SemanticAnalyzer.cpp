#include "SemanticAnalyzer.h"
#include <iostream>

using namespace std;

void SemanticAnalyzer::reportError(int line, int column, const string &message)
{
    errors.push_back(
        "Line " + to_string(line) +
        ", Column " + to_string(column) +
        ": Semantic Error - " + message);
}

bool SemanticAnalyzer::isAssignable(DataType target, DataType value) const
{
    if (target == DataType::Unknown || value == DataType::Unknown)
        return true;

    if (value == DataType::Void)
        return false;

    if (target == value)
        return true;

    // Allow widening int -> float; reject narrowing float -> int
    if (target == DataType::Float && value == DataType::Int)
        return true;

    return false;
}

bool SemanticAnalyzer::analyze(ProgramNode *program)
{
    errors.clear();
    if (!program)
        return false;

    // Pass 1: Register top-level functions (supports recursion and forward calls)
    registerTopLevelFunctions(program);

    // Pass 2: Analyze all statements and build full symbol table
    for (const auto &stmt : program->statements)
    {
        analyzeStmt(stmt.get());
    }

    return errors.empty();
}

void SemanticAnalyzer::registerTopLevelFunctions(ProgramNode *program)
{
    for (const auto &stmt : program->statements)
    {
        if (auto *func = dynamic_cast<FuncStmt *>(stmt.get()))
        {
            Symbol sym;
            sym.name = func->name;
            sym.type = DataType::Int; // Refined when body is analyzed
            sym.kind = SymbolKind::Function;
            sym.memoryLocation = "func_" + func->name;
            sym.line = func->nameLine;
            sym.column = func->nameColumn;
            sym.isGlobal = true;
            sym.isInitialized = true;
            sym.paramTypes.assign(func->params.size(), DataType::Int);

            Symbol *inserted = symbolTable.insert(sym);
            if (!inserted)
            {
                reportError(func->nameLine, func->nameColumn,
                            "Duplicate declaration of function '" + func->name + "'");
            }
            else
            {
                func->resolvedSymbol = inserted;
            }
        }
    }
}

void SemanticAnalyzer::analyzeStmt(StmtNode *stmt)
{
    if (!stmt)
        return;

    if (auto *s = dynamic_cast<LetStmt *>(stmt))
        analyzeLet(s);
    else if (auto *s = dynamic_cast<AssignStmt *>(stmt))
        analyzeAssign(s);
    else if (auto *s = dynamic_cast<IfStmt *>(stmt))
        analyzeIf(s);
    else if (auto *s = dynamic_cast<WhileStmt *>(stmt))
        analyzeWhile(s);
    else if (auto *s = dynamic_cast<PrintStmt *>(stmt))
        analyzePrint(s);
    else if (auto *s = dynamic_cast<ReadStmt *>(stmt))
        analyzeRead(s);
    else if (auto *s = dynamic_cast<FuncStmt *>(stmt))
        analyzeFunc(s);
    else if (auto *s = dynamic_cast<ReturnStmt *>(stmt))
        analyzeReturn(s);
    else if (auto *s = dynamic_cast<BlockStmt *>(stmt))
        analyzeBlock(s, true);
    else if (auto *s = dynamic_cast<ExprStmt *>(stmt))
        analyzeExpr(s->expression.get());
}

void SemanticAnalyzer::analyzeBlock(BlockStmt *block, bool createNewScope)
{
    if (!block)
        return;

    if (createNewScope)
    {
        blockCounter++;
        symbolTable.enterScope("block_" + to_string(blockCounter));
    }

    for (const auto &stmt : block->statements)
    {
        analyzeStmt(stmt.get());
    }

    if (createNewScope)
    {
        symbolTable.exitScope();
    }
}

void SemanticAnalyzer::analyzeLet(LetStmt *stmt)
{
    DataType initType = DataType::Unknown;
    if (stmt->initializer)
    {
        initType = analyzeExpr(stmt->initializer.get());
    }

    DataType varType = stmt->declaredType;
    if (varType == DataType::Unknown)
    {
        varType = (initType == DataType::Float) ? DataType::Float : DataType::Int;
    }

    if (stmt->initializer && !isAssignable(varType, initType))
    {
        reportError(stmt->nameLine, stmt->nameColumn,
                    "Invalid initialization of variable '" + stmt->name +
                        "': cannot assign '" + dataTypeToString(initType) +
                        "' to '" + dataTypeToString(varType) + "'");
    }

    Symbol sym;
    sym.name = stmt->name;
    sym.type = varType;
    sym.kind = SymbolKind::Variable;
    sym.line = stmt->nameLine;
    sym.column = stmt->nameColumn;
    sym.isInitialized = (stmt->initializer != nullptr);

    if (inFunction)
    {
        currentLocalOffset -= 4;
        sym.memoryLocation = to_string(currentLocalOffset) + "($fp)";
        sym.isGlobal = false;
    }
    else
    {
        if (symbolTable.isGlobalScope())
            sym.memoryLocation = "g_" + stmt->name;
        else
            sym.memoryLocation = "g_" + stmt->name + "_" + to_string(++globalVarCounter);
        sym.isGlobal = true;
    }

    Symbol *inserted = symbolTable.insert(sym);
    if (!inserted)
    {
        reportError(stmt->nameLine, stmt->nameColumn,
                    "Duplicate declaration of variable '" + stmt->name +
                        "' in scope '" + symbolTable.getCurrentScopeName() + "'");
        if (inFunction)
            currentLocalOffset += 4;
    }
    else
    {
        stmt->resolvedSymbol = inserted;
    }
}

void SemanticAnalyzer::analyzeAssign(AssignStmt *stmt)
{
    Symbol *sym = symbolTable.search(stmt->name);
    DataType rhsType = analyzeExpr(stmt->value.get());

    if (!sym)
    {
        if (symbolTable.existsInAnyOtherScope(stmt->name))
        {
            reportError(stmt->nameLine, stmt->nameColumn,
                        "Scope violation: variable '" + stmt->name +
                            "' is not accessible in scope '" + symbolTable.getCurrentScopeName() + "'");
        }
        else
        {
            reportError(stmt->nameLine, stmt->nameColumn,
                        "Undeclared variable '" + stmt->name + "'");
        }
        return;
    }

    if (sym->kind == SymbolKind::Function)
    {
        reportError(stmt->nameLine, stmt->nameColumn,
                    "Invalid assignment: cannot assign to function '" + stmt->name + "'");
        return;
    }

    if (!isAssignable(sym->type, rhsType))
    {
        reportError(stmt->nameLine, stmt->nameColumn,
                    "Invalid assignment to '" + stmt->name +
                        "': cannot assign '" + dataTypeToString(rhsType) +
                        "' to '" + dataTypeToString(sym->type) + "'");
        return;
    }

    symbolTable.updateInitialized(stmt->name, true);
    stmt->resolvedSymbol = sym;
}

void SemanticAnalyzer::analyzeIf(IfStmt *stmt)
{
    DataType condType = analyzeExpr(stmt->condition.get());
    if (condType == DataType::Void)
    {
        reportError(stmt->condition->line, stmt->condition->column,
                    "Invalid condition in 'if' statement: expression has type 'void'");
    }

    analyzeStmt(stmt->thenBranch.get());
    if (stmt->elseBranch)
        analyzeStmt(stmt->elseBranch.get());
}

void SemanticAnalyzer::analyzeWhile(WhileStmt *stmt)
{
    DataType condType = analyzeExpr(stmt->condition.get());
    if (condType == DataType::Void)
    {
        reportError(stmt->condition->line, stmt->condition->column,
                    "Invalid condition in 'while' statement: expression has type 'void'");
    }

    analyzeStmt(stmt->body.get());
}

void SemanticAnalyzer::analyzePrint(PrintStmt *stmt)
{
    DataType exprType = analyzeExpr(stmt->expression.get());
    if (exprType == DataType::Void)
    {
        reportError(stmt->expression->line, stmt->expression->column,
                    "Invalid argument to 'print': cannot print 'void' expression");
    }
}

void SemanticAnalyzer::analyzeRead(ReadStmt *stmt)
{
    Symbol *sym = symbolTable.search(stmt->varName);
    if (!sym)
    {
        if (symbolTable.existsInAnyOtherScope(stmt->varName))
        {
            reportError(stmt->varLine, stmt->varColumn,
                        "Scope violation: variable '" + stmt->varName +
                            "' is not accessible in scope '" + symbolTable.getCurrentScopeName() + "'");
        }
        else
        {
            reportError(stmt->varLine, stmt->varColumn,
                        "Undeclared variable '" + stmt->varName + "' in 'read' statement");
        }
        return;
    }

    if (sym->kind == SymbolKind::Function)
    {
        reportError(stmt->varLine, stmt->varColumn,
                    "Invalid 'read' target: '" + stmt->varName + "' is a function");
        return;
    }

    symbolTable.updateInitialized(stmt->varName, true);
    stmt->resolvedSymbol = sym;
}

void SemanticAnalyzer::analyzeFunc(FuncStmt *stmt)
{
    if (inFunction || !symbolTable.isGlobalScope())
    {
        reportError(stmt->nameLine, stmt->nameColumn,
                    "Scope violation: function '" + stmt->name +
                        "' must be declared at global scope");
        return;
    }

    if (!stmt->resolvedSymbol)
        return;

    bool prevInFunction = inFunction;
    Symbol *prevFunction = currentFunction;
    int prevLocalOffset = currentLocalOffset;

    inFunction = true;
    currentFunction = stmt->resolvedSymbol;
    currentFuncHasValueReturn = false;
    currentFuncInferredReturn = DataType::Void;
    currentLocalOffset = 0;

    symbolTable.enterScope("func:" + stmt->name);

    // Parameters live above saved $fp (0($fp)) and saved $ra (4($fp))
    for (size_t i = 0; i < stmt->params.size(); ++i)
    {
        ParamInfo &p = stmt->params[i];
        Symbol paramSym;
        paramSym.name = p.name;
        paramSym.type = DataType::Int;
        paramSym.kind = SymbolKind::Parameter;
        paramSym.memoryLocation = to_string(8 + static_cast<int>(i) * 4) + "($fp)";
        paramSym.line = p.line;
        paramSym.column = p.column;
        paramSym.isGlobal = false;
        paramSym.isInitialized = true;

        Symbol *inserted = symbolTable.insert(paramSym);
        if (!inserted)
        {
            reportError(p.line, p.column,
                        "Duplicate parameter '" + p.name +
                            "' in function '" + stmt->name + "'");
        }
        else
        {
            p.resolvedSymbol = inserted;
        }
    }

    analyzeBlock(stmt->body.get(), false);

    stmt->resolvedSymbol->localFrameSize = -currentLocalOffset;
    stmt->resolvedSymbol->type = currentFuncHasValueReturn
                                     ? currentFuncInferredReturn
                                     : DataType::Void;

    symbolTable.exitScope();

    inFunction = prevInFunction;
    currentFunction = prevFunction;
    currentLocalOffset = prevLocalOffset;
}

void SemanticAnalyzer::analyzeReturn(ReturnStmt *stmt)
{
    if (!inFunction || !currentFunction)
    {
        reportError(stmt->line, stmt->column,
                    "Scope violation: 'return' statement used outside of a function");
        return;
    }

    if (stmt->expression)
    {
        DataType retType = analyzeExpr(stmt->expression.get());
        if (retType == DataType::Void)
        {
            reportError(stmt->expression->line, stmt->expression->column,
                        "Invalid return expression: cannot return 'void'");
        }
        else if (retType != DataType::Unknown)
        {
            if (!currentFuncHasValueReturn)
            {
                currentFuncHasValueReturn = true;
                currentFuncInferredReturn = retType;
            }
            else if (currentFuncInferredReturn == DataType::Int && retType == DataType::Float)
            {
                currentFuncInferredReturn = DataType::Float;
            }
        }
    }
}

DataType SemanticAnalyzer::analyzeExpr(ExprNode *expr)
{
    if (!expr)
        return DataType::Unknown;

    if (auto *e = dynamic_cast<IntLiteralExpr *>(expr))
    {
        e->evalType = DataType::Int;
        return e->evalType;
    }

    if (auto *e = dynamic_cast<FloatLiteralExpr *>(expr))
    {
        e->evalType = DataType::Float;
        return e->evalType;
    }

    if (auto *e = dynamic_cast<IdentifierExpr *>(expr))
    {
        Symbol *sym = symbolTable.search(e->name);
        if (!sym)
        {
            if (symbolTable.existsInAnyOtherScope(e->name))
            {
                reportError(e->line, e->column,
                            "Scope violation: identifier '" + e->name +
                                "' is not accessible in scope '" + symbolTable.getCurrentScopeName() + "'");
            }
            else
            {
                reportError(e->line, e->column,
                            "Undeclared variable '" + e->name + "'");
            }
            e->evalType = DataType::Unknown;
            return e->evalType;
        }

        if (sym->kind == SymbolKind::Function)
        {
            reportError(e->line, e->column,
                        "Invalid use of function '" + e->name + "' as a variable");
            e->evalType = DataType::Unknown;
            return e->evalType;
        }

        e->resolvedSymbol = sym;
        e->evalType = sym->type;
        return e->evalType;
    }

    if (auto *e = dynamic_cast<UnaryExpr *>(expr))
    {
        DataType opType = analyzeExpr(e->operand.get());
        if (opType == DataType::Void)
        {
            reportError(e->line, e->column,
                        "Invalid operand of type 'void' for unary operator '" + e->op + "'");
            e->evalType = DataType::Unknown;
        }
        else if (e->op == "!")
        {
            e->evalType = DataType::Int;
        }
        else
        {
            e->evalType = opType;
        }
        return e->evalType;
    }

    if (auto *e = dynamic_cast<BinaryExpr *>(expr))
    {
        DataType leftType = analyzeExpr(e->left.get());
        DataType rightType = analyzeExpr(e->right.get());

        if (leftType == DataType::Void || rightType == DataType::Void)
        {
            reportError(e->line, e->column,
                        "Invalid 'void' operand for binary operator '" + e->op + "'");
            e->evalType = DataType::Unknown;
            return e->evalType;
        }

        if (leftType == DataType::Unknown || rightType == DataType::Unknown)
        {
            e->evalType = DataType::Unknown;
            return e->evalType;
        }

        if (e->op == "%")
        {
            if (leftType != DataType::Int || rightType != DataType::Int)
            {
                reportError(e->line, e->column,
                            "Invalid operands for '%': modulo operator requires 'int' operands");
                e->evalType = DataType::Unknown;
                return e->evalType;
            }
            e->evalType = DataType::Int;
            return e->evalType;
        }

        if (e->op == "+" || e->op == "-" || e->op == "*" || e->op == "/")
        {
            e->evalType = (leftType == DataType::Float || rightType == DataType::Float)
                              ? DataType::Float
                              : DataType::Int;
            return e->evalType;
        }

        e->evalType = DataType::Int;
        return e->evalType;
    }

    if (auto *e = dynamic_cast<CallExpr *>(expr))
    {
        auto *idCallee = dynamic_cast<IdentifierExpr *>(e->callee.get());
        if (!idCallee)
        {
            reportError(e->line, e->column,
                        "Invalid function call: callee is not a function identifier");
            e->evalType = DataType::Unknown;
            return e->evalType;
        }

        Symbol *funcSym = symbolTable.search(idCallee->name);
        if (!funcSym)
        {
            reportError(idCallee->line, idCallee->column,
                        "Incorrect function call: undeclared function '" + idCallee->name + "'");
            e->evalType = DataType::Unknown;
            return e->evalType;
        }

        if (funcSym->kind != SymbolKind::Function)
        {
            reportError(idCallee->line, idCallee->column,
                        "Incorrect function call: '" + idCallee->name + "' is not a function");
            e->evalType = DataType::Unknown;
            return e->evalType;
        }

        if (e->arguments.size() != funcSym->paramTypes.size())
        {
            reportError(e->line, e->column,
                        "Incorrect function call to '" + idCallee->name +
                            "': expected " + to_string(funcSym->paramTypes.size()) +
                            " argument(s), got " + to_string(e->arguments.size()));
        }

        for (size_t i = 0; i < e->arguments.size(); ++i)
        {
            DataType argType = analyzeExpr(e->arguments[i].get());
            if (argType == DataType::Void)
            {
                reportError(e->arguments[i]->line, e->arguments[i]->column,
                            "Invalid argument " + to_string(i + 1) +
                                " in call to '" + idCallee->name + "': cannot pass 'void'");
            }
            else if (i < funcSym->paramTypes.size() &&
                     !isAssignable(funcSym->paramTypes[i], argType))
            {
                reportError(e->arguments[i]->line, e->arguments[i]->column,
                            "Invalid argument " + to_string(i + 1) +
                                " in call to '" + idCallee->name + "': expected '" +
                                dataTypeToString(funcSym->paramTypes[i]) + "', got '" +
                                dataTypeToString(argType) + "'");
            }
        }

        e->resolvedFunc = funcSym;
        e->evalType = funcSym->type;
        return e->evalType;
    }

    return DataType::Unknown;
}

const SymbolTable &SemanticAnalyzer::getSymbolTable() const
{
    return symbolTable;
}

const vector<string> &SemanticAnalyzer::getErrors() const
{
    return errors;
}

void SemanticAnalyzer::printErrors() const
{
    cout << "\nSemantic Errors:\n";
    for (const string &err : errors)
        cout << err << endl;
}