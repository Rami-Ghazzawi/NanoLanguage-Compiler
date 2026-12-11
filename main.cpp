#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>

#include "Lexer.h"
#include "Parser.h"
#include "SemanticAnalyzer.h"
#include "CodeGenerator.h"

using namespace std;

int main()
{
    ifstream file("source.nl");

    if (!file.is_open())
    {
        cerr << "Error: Could not open source.nl\n";
        return 1;
    }

    stringstream buffer;
    buffer << file.rdbuf();

    string source = buffer.str();
    file.close();

    // Phase 1: Lexical Analysis
    Lexer lexer(source);
    vector<Token> tokens = lexer.tokenize();
    cout << "Lexical Analysis Completed.\n";

    // Phase 2: Syntax Analysis
    Parser parser(tokens);
    cout << "\nStarting Syntax Analysis...\n";

    if (!parser.parse())
    {
        cout << "\nSyntax Analysis Failed!\n";
        parser.printErrors();
        return 1;
    }

    cout << "\nSyntax Analysis Successful!\n";
    parser.printRules();

    // Phase 3: Symbol Table & Semantic Analysis
    SemanticAnalyzer semantic;
    cout << "\nStarting Semantic Analysis...\n";

    if (!semantic.analyze(parser.getAST()))
    {
        cout << "\nSemantic Analysis Failed!\n";
        semantic.getSymbolTable().display();
        semantic.printErrors();
        return 1;
    }

    cout << "\nSemantic Analysis Successful!\n";
    semantic.getSymbolTable().display();

    // Phase 4: MIPS Code Generation
    CodeGenerator codegen;
    cout << "\nStarting MIPS Code Generation...\n";

    if (codegen.generate(parser.getAST(), semantic.getSymbolTable(), "output.asm"))
    {
        cout << "MIPS Code Generation Successful! Saved to output.asm\n";
    }
    else
    {
        cout << "MIPS Code Generation Failed!\n";
        return 1;
    }

    return 0;
}