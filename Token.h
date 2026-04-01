#ifndef TOKEN_H
#define TOKEN_H

#include <string>

enum class TokenType
{
    LEFT_PAREN, RIGHT_PAREN,
    LEFT_BRACE, RIGHT_BRACE,
    COMMA, SEMICOLON,
    PLUS, MINUS, STAR, SLASH,
    ASSIGN,

    EQUAL_EQUAL,
    NOT_EQUAL,
    GREATER,
    GREATER_EQUAL,
    LESS,
    LESS_EQUAL,

    IDENTIFIER,
    NUMBER,
    STRING,

    KW_SAYI,
    KW_METIN,
    KW_MANTIKSAL,
    KW_YAZDIR,
    KW_EGER,
    KW_DEGILSE,
    KW_IKEN,
    KW_DOGRU,
    KW_YANLIS,

    END_OF_FILE
};

struct Token
{
    TokenType type;
    std::string lexeme;
    int line;

    Token(TokenType t, const std::string& l, int ln)
        : type(t), lexeme(l), line(ln) {}
};

#endif