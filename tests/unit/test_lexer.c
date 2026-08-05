#include <stdio.h>
#include <stdlib.h>
#include "lexer.h"
#include "error.h"

int main(void) {
    ErrorList errors;
    err_init(&errors);

    const char *src = "jodi a >= 5 && b == 10 { ferot sotti; }\n a & b | c";
    int count = 0;
    Token *tokens = lexer_scan(src, &count, &errors);

    /* 
     * jodi (T_IF)
     * a (T_IDENT)
     * >= (T_GTE)
     * 5 (T_NUMBER)
     * && (T_AND)
     * b (T_IDENT)
     * == (T_EQ)
     * 10 (T_NUMBER)
     * { (T_LBRACE)
     * ferot (T_RETURN)
     * sotti (T_TRUE)
     * ; (T_SEMICOLON)
     * } (T_RBRACE)
     * a (T_IDENT)
     * & (E_LEXICAL)
     * b (T_IDENT)
     * | (E_LEXICAL)
     * c (T_IDENT)
     * EOF (T_EOF)
     */
    
    if (count != 17) { /* 16 valid tokens + EOF */
        printf("FAIL: Expected 17 tokens, got %d\n", count);
        return 1;
    }

    if (tokens[0].type != T_IF) return 1;
    if (tokens[1].type != T_IDENT) return 1;
    if (tokens[2].type != T_GTE) return 1;
    if (tokens[4].type != T_AND) return 1;
    if (tokens[6].type != T_EQ) return 1;

    if (errors.count != 2) {
        printf("FAIL: Expected 2 errors for single & and |, got %d\n", errors.count);
        return 1;
    }

    printf("All lexer manual tests passed.\n");
    tokens_free(tokens, count);
    err_free(&errors);
    return 0;
}
