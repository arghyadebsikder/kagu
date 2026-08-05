#include <stdio.h>
#include <stdlib.h>
#include "lexer.h"
#include "parser.h"
#include "codegen.h"
#include "ast.h"
#include "error.h"

void test_expr(const char *src) {
    printf("Input: %s\n", src);
    ErrorList errors;
    errors.items = NULL;
    errors.count = 0;
    errors.cap = 0;

    int token_count = 0;
    Token *tokens = lexer_scan(src, &token_count, &errors);

    Parser p;
    parser_init(&p, tokens, token_count, &errors);
    Node *expr = parse_expression(&p);

    if (expr) {
        StrBuf out;
        sb_init(&out);
        codegen_expression(&out, expr);
        printf("Output: %s\n", out.data ? out.data : "");
        sb_free(&out);
    } else {
        printf("Output: (failed to parse)\n");
    }
    
    tokens_free(tokens, token_count);
    ast_arena_free_all();
    ast_arena_reset();
    if (errors.items) free(errors.items);
    printf("---\n");
}

int main() {
    test_expr("2 + 3 * 4");
    test_expr("(2 + 3) * 4");
    test_expr("10 - 3 - 2");
    test_expr("a = b = 5");
    test_expr("!x && y");
    test_expr("10 - (3 - 2)");
    return 0;
}
