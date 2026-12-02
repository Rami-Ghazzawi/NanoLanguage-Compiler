
#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>

#include "Lexer.h"
#include "Parser.h"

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

    Lexer lexer(source);
    vector<Token> tokens = lexer.tokenize();

    cout << "Lexical Analysis Completed.\n";

    Parser parser(tokens);

    cout << "\nStarting Syntax Analysis...\n";

    if (parser.parse())
    {
        cout << "\nSyntax Analysis Successful!\n";
        parser.printRules();
    }
    else
    {
        cout << "\nSyntax Analysis Failed!\n";
        parser.printErrors();
    }

    return 0;
}
