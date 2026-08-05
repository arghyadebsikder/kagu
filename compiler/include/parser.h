#ifndef BNLANG_PARSER_H
#define BNLANG_PARSER_H

#include "token.h"
#include "ast.h"
#include "error.h"
#include <stdbool.h>

typedef struct {
    Token *tokens;
    int count;
    int current;
    int depth;
    bool panic;
    bool in_function;
    ErrorList *errors;
} Parser;

void parser_init(Parser *p, Token *tokens, int count, ErrorList *errors);
Node *parse_program(Parser *p);
Node *parse_expression(Parser *p);

#endif /* BNLANG_PARSER_H */
