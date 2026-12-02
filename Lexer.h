#ifndef LEXER_H
#define LEXER_H

#include "Token.h"
#include <string>
#include <vector>

class Lexer
{
private:
    std::string source;

public:
    Lexer(const std::string &source);

    std::vector<Token> tokenize();
};

#endif