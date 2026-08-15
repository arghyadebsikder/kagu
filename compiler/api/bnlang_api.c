#ifdef __EMSCRIPTEN__
  #include <emscripten/emscripten.h>
#else
  #define EMSCRIPTEN_KEEPALIVE
#endif

#include "ast.h"
#include "symtab.h"
#include "lexer.h"
#include "parser.h"
#include "semantic.h"
#include "codegen.h"
#include "interp.h"
#include "json_out.h"
#include "error.h"
#include "strbuf.h"
#include <stdlib.h>
#include <string.h>
#include <time.h>

/*
 * Globals listed here for reset_all() maintenance:
 * - symtab.c: scopes, scope_depth
 * - ast.c: arena, arena_count, arena_cap
 * - semantic.c: in_function, loop_depth
 * - interp.c: func_table, func_table_count, box_arena_head
 */
void reset_all(void) {
    ast_arena_free_all();
    ast_arena_reset();
    st_init();
    semantic_reset();
    interp_reset();
}

static char *internal_compile(const char *source, const char *stdin_data) {
    reset_all();

    CompilerTimings timings = {0};
    ErrorList errors;
    err_init(&errors);

    // Lex
    clock_t t0 = clock();
    int token_count = 0;
    Token *tokens = lexer_scan(source, &token_count, &errors);
    timings.lex_ms = ((double)(clock() - t0)) / CLOCKS_PER_SEC * 1000.0;

    Node *ast = NULL;
    char *ast_str = NULL;
    char *c_code_str = NULL;
    char *output_str = NULL;

    // Parse
    clock_t t1 = clock();
    Parser parser;
    parser_init(&parser, tokens, token_count, &errors);
    ast = parse_program(&parser);
    timings.parse_ms = ((double)(clock() - t1)) / CLOCKS_PER_SEC * 1000.0;
    
    if (ast) {
        ast_str = ast_to_string(ast);
    }

    // Semantic Analysis
    if (ast) {
        clock_t t2 = clock();
        semantic_analyze(ast, &errors);
        timings.semantic_ms = ((double)(clock() - t2)) / CLOCKS_PER_SEC * 1000.0;
    }

    int success = (errors.count == 0);

    // Code Generation & Interpretation
    if (success && ast) {
        clock_t t3 = clock();
        StrBuf c_code_buf;
        sb_init(&c_code_buf);
        codegen_program(&c_code_buf, ast);
        c_code_str = sb_take(&c_code_buf);
        sb_free(&c_code_buf);
        timings.codegen_ms = ((double)(clock() - t3)) / CLOCKS_PER_SEC * 1000.0;

        StrBuf output_buf;
        sb_init(&output_buf);
        interp_run(ast, &output_buf, &errors, stdin_data);
        output_str = sb_take(&output_buf);
        sb_free(&output_buf);

        if (errors.count > 0) {
            success = 0;
        }
    }

    err_sort(&errors);
    char *json = generate_json_output(
        success,
        c_code_str ? c_code_str : "",
        output_str ? output_str : "",
        &errors,
        tokens,
        token_count,
        ast_str ? ast_str : "",
        &timings
    );

    // Cleanup for the current run
    if (tokens) {
        tokens_free(tokens, token_count);
    }
    if (ast_str) free(ast_str);
    if (c_code_str) free(c_code_str);
    if (output_str) free(output_str);
    err_free(&errors);
    
    ast_arena_free_all();
    ast_arena_reset();

    return json;
}

EMSCRIPTEN_KEEPALIVE
char *bnlang_compile(const char *source) {
    if (!source) return NULL;
    return internal_compile(source, NULL);
}

EMSCRIPTEN_KEEPALIVE
char *bnlang_compile_with_input(const char *source, const char *stdin_data) {
    if (!source) return NULL;
    return internal_compile(source, stdin_data);
}

EMSCRIPTEN_KEEPALIVE
void bnlang_free(char *ptr) {
    if (ptr) {
        free(ptr);
    }
}
