#ifndef TOKEN_H
#define TOKEN_H

#include <string>

enum class TokenType
{
    Keyword,
    Identifier,
    IntegerLiteral,
    FloatLiteral,
    ArithmeticOperator,
    AssignmentOperator,
    RelationalOperator,
    LogicalOperator,
    Delimiter,
    Unknown,
    EndOfFile
};

struct Token
{
    TokenType type;
    std::string lexeme;
    int line;
    int column;
};

inline std::string tokenTypeToString(TokenType type)
{
    switch (type)
    {
    case TokenType::Keyword:
        return "KEYWORD";

    case TokenType::Identifier:
        return "ID";

    case TokenType::IntegerLiteral:
        return "INT_LITERAL";

    case TokenType::FloatLiteral:
        return "FLOAT_LITERAL";

    case TokenType::ArithmeticOperator:
        return "ARITH_OP";

    case TokenType::AssignmentOperator:
        return "ASSIGN_OP";

    case TokenType::RelationalOperator:
        return "REL_OP";

    case TokenType::LogicalOperator:
        return "LOGIC_OP";

    case TokenType::Delimiter:
        return "DELIM";

    case TokenType::Unknown:
        return "UNKNOWN";

    case TokenType::EndOfFile:
        return "EOF";
    }

    return "UNKNOWN";
}

#endif