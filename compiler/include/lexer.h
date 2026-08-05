#ifndef BNLANG_LEXER_H
#define BNLANG_LEXER_H

#include "token.h"
#include "error.h"

typedef struct {
    const char *src;
    int  start;       /* start of current lexeme */
    int  current;     /* current scan position   */
    int  line;
    int  col;
    ErrorList *errors;
} Lexer;

Token *lexer_scan(const char *src, int *out_count, ErrorList *errors);
void   tokens_free(Token *tokens, int count);

#endif /* BNLANG_LEXER_H */
