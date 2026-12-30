#ifndef BNLANG_TOKEN_H
#define BNLANG_TOKEN_H

typedef enum {
    /* Basic types */
    T_TYPE_INT,
    T_TYPE_FLOAT,
    T_TYPE_STR,
    T_TYPE_CHAR,

    /* Keywords */
    T_PRINT,
    T_INPUT,
    T_IF,
    T_ELSE,
    T_WHILE,
    T_FOR,
    T_FUNC,
    T_RETURN,
    T_BREAK,
    T_TRUE,
    T_FALSE,

    /* Literals */
    T_IDENT,
    T_NUMBER,
    T_STRING,
    T_CHAR_LIT,

    /* Operators and punctuation */
    T_PLUS,
    T_MINUS,
    T_STAR,
    T_SLASH,
    T_MOD,
    T_ASSIGN,
    T_EQ,
    T_NEQ,
    T_LT,
    T_LTE,
    T_GT,
    T_GTE,
    T_AND,
    T_OR,
    T_BANG,
    T_INC,
    T_DEC,
    T_PLUS_EQ,
    T_MINUS_EQ,
    T_STAR_EQ,
    T_SLASH_EQ,
    T_MOD_EQ,
    T_LBRACKET,
    T_RBRACKET,
    T_DOT,
    T_LPAREN,
    T_RPAREN,
    T_LBRACE,
    T_RBRACE,
    T_SEMICOLON,
    T_COMMA,

    /* Special */
    T_ARRSIZE,
    T_POINTER,
    T_ADDR,
    T_DEREF,
    T_NULL,
    T_LENGTH,
    T_PRECISION,
    T_EOF
} TokenType;

typedef struct {
    TokenType type;
    char     *lexeme;    /* owned, malloc'd */
    int       line;
    int       col;
    union {
        double num;
        char  *str;
        int    ch;
    } literal;
} Token;

#endif /* BNLANG_TOKEN_H */

