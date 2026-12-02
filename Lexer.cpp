#include "Lexer.h"

#include <unordered_set>
#include <cctype>

using namespace std;

Lexer::Lexer(const string &source)
{
    this->source = source;
}

vector<Token> Lexer::tokenize()
{
    unordered_set<string> keywords = {
        "let", "func", "if", "else", "while",
        "return", "print", "read", "int", "float"};

    unordered_set<char> delimiters = {
        '(', ')', '{', '}',
        ';', ','};

    unordered_set<string> arithmeticOperators = {
        "+", "-", "*", "/", "%"};

    unordered_set<string> relationalOperators = {
        "==", "!=", "<", ">", "<=", ">="};

    unordered_set<string> logicalOperators = {
        "&&", "||", "!"};

    vector<Token> tokens;

    size_t i = 0;

    int line = 1;
    int column = 1;

    while (i < source.length())
    {
        char current = source[i];

        // Ignore whitespace
        if (isspace(static_cast<unsigned char>(current)))
        {
            if (current == '\n')
            {
                line++;
                column = 1;
            }
            else
            {
                column++;
            }

            i++;
            continue;
        }

        // Comments
        if (current == '#')
        {
            while (i < source.length() && source[i] != '\n')
            {
                i++;
                column++;
            }

            continue;
        }

        int startColumn = column;

        // Identifier or Keyword
        if (isalpha(static_cast<unsigned char>(current)) ||
            current == '_')
        {
            string word;

            while (i < source.length() &&
                   (isalnum(static_cast<unsigned char>(source[i])) ||
                    source[i] == '_'))
            {
                word += source[i];
                i++;
                column++;
            }

            if (keywords.count(word))
            {
                tokens.push_back({TokenType::Keyword,
                                  word,
                                  line,
                                  startColumn});
            }
            else
            {
                tokens.push_back({TokenType::Identifier,
                                  word,
                                  line,
                                  startColumn});
            }

            continue;
        }

        // Number
        if (isdigit(static_cast<unsigned char>(current)))
        {
            string number;
            bool isFloat = false;

            while (i < source.length() &&
                   isdigit(static_cast<unsigned char>(source[i])))
            {
                number += source[i];
                i++;
                column++;
            }

            if (i < source.length() &&
                source[i] == '.' &&
                i + 1 < source.length() &&
                isdigit(static_cast<unsigned char>(source[i + 1])))
            {
                isFloat = true;

                number += source[i];
                i++;
                column++;

                while (i < source.length() &&
                       isdigit(static_cast<unsigned char>(source[i])))
                {
                    number += source[i];
                    i++;
                    column++;
                }
            }

            tokens.push_back({isFloat ? TokenType::FloatLiteral
                                      : TokenType::IntegerLiteral,
                              number,
                              line,
                              startColumn});

            continue;
        }

        // Two-character operators
        if (i + 1 < source.length())
        {
            string twoChars = source.substr(i, 2);

            if (relationalOperators.count(twoChars))
            {
                tokens.push_back({TokenType::RelationalOperator,
                                  twoChars,
                                  line,
                                  startColumn});

                i += 2;
                column += 2;
                continue;
            }

            if (logicalOperators.count(twoChars))
            {
                tokens.push_back({TokenType::LogicalOperator,
                                  twoChars,
                                  line,
                                  startColumn});

                i += 2;
                column += 2;
                continue;
            }
        }

        // Delimiters
        if (delimiters.count(current))
        {
            tokens.push_back({TokenType::Delimiter,
                              string(1, current),
                              line,
                              startColumn});

            i++;
            column++;
            continue;
        }

        // Single-character operators
        string op(1, current);

        if (arithmeticOperators.count(op))
        {
            tokens.push_back({TokenType::ArithmeticOperator,
                              op,
                              line,
                              startColumn});

            i++;
            column++;
            continue;
        }

        if (op == "=")
        {
            tokens.push_back({TokenType::AssignmentOperator,
                              op,
                              line,
                              startColumn});

            i++;
            column++;
            continue;
        }

        if (relationalOperators.count(op))
        {
            tokens.push_back({TokenType::RelationalOperator,
                              op,
                              line,
                              startColumn});

            i++;
            column++;
            continue;
        }

        if (logicalOperators.count(op))
        {
            tokens.push_back({TokenType::LogicalOperator,
                              op,
                              line,
                              startColumn});

            i++;
            column++;
            continue;
        }

        // Unknown character
        tokens.push_back({TokenType::Unknown,
                          op,
                          line,
                          startColumn});

        i++;
        column++;
    }

    tokens.push_back({TokenType::EndOfFile,
                      "EOF",
                      line,
                      column});

    return tokens;
}