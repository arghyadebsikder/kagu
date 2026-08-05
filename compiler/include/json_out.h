#ifndef BNLANG_JSON_OUT_H
#define BNLANG_JSON_OUT_H

#include "error.h"
#include "token.h"

typedef struct {
    double lex_ms;
    double parse_ms;
    double semantic_ms;
    double codegen_ms;
} CompilerTimings;

char *generate_json_output(
    int ok,
    const char *c_code,
    const char *output,
    const ErrorList *errors,
    const Token *tokens,
    int token_count,
    const char *ast_str,
    const CompilerTimings *timings
);

#endif /* BNLANG_JSON_OUT_H */
