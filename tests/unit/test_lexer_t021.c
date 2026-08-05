#include <stdio.h>
#include <stdlib.h>
#include "lexer.h"
#include "error.h"
#include "token.h"

int main() {
    const char *src = "// comment line\nshongkha a = 42;\ndoshomik b = 3.14;\nlekha c = \"hello\\nworld\";\nlekha d = \"unterminated\n";
    ErrorList errors;
    err_init(&errors);

    int count = 0;
    Token *tokens = lexer_scan(src, &count, &errors);

    printf("Tokens:\n");
    for (int i = 0; i < count; i++) {
        printf("Type: %d, Lexeme: %s\n", tokens[i].type, tokens[i].lexeme);
        if (tokens[i].type == T_NUMBER) {
            printf("  num: %f\n", tokens[i].literal.num);
        } else if (tokens[i].type == T_STRING) {
            printf("  str: %s\n", tokens[i].literal.str);
        }
    }

    printf("\nErrors:\n");
    for (int i = 0; i < errors.count; i++) {
        printf("Line %d, Col %d: %s\n", errors.items[i].line, errors.items[i].col, errors.items[i].message);
    }

    tokens_free(tokens, count);
    err_free(&errors);
    return 0;
}
