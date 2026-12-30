#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include "lexer.h"
#include "parser.h"
#include "error.h"
#include "ast.h"
#include "keywords.h"
#include "messages.h"
#include "semantic.h"
#include "symtab.h"

static void test_ghor_parse_digits(void) {
    ErrorList errors;
    err_init(&errors);
    int count = 0;
    Token *tokens = lexer_scan("pi.ghor(2)", &count, &errors);
    assert(errors.count == 0);

    Parser p;
    parser_init(&p, tokens, count, &errors);
    Node *expr = parse_expression(&p);
    assert(errors.count == 0);
    assert(expr != NULL);
    assert(expr->type == N_PRECISION);
    assert(expr->as.precision.digits == 2);
    assert(expr->as.precision.value != NULL);
    assert(expr->as.precision.value->type == N_VARIABLE);
    assert(strcmp(expr->as.precision.value->as.variable.name, "pi") == 0);

    tokens_free(tokens, count);
    err_free(&errors);
    ast_arena_free_all();
    printf("test_ghor_parse_digits passed\n");
}

static void test_ghor_parse_zero(void) {
    ErrorList errors;
    err_init(&errors);
    int count = 0;
    Token *tokens = lexer_scan("pi.ghor(0)", &count, &errors);
    assert(errors.count == 0);

    Parser p;
    parser_init(&p, tokens, count, &errors);
    Node *expr = parse_expression(&p);
    assert(errors.count == 0);
    assert(expr != NULL);
    assert(expr->type == N_PRECISION);
    assert(expr->as.precision.digits == 0);

    tokens_free(tokens, count);
    err_free(&errors);
    ast_arena_free_all();
    printf("test_ghor_parse_zero passed\n");
}

static void test_ghor_parse_index(void) {
    ErrorList errors;
    err_init(&errors);
    int count = 0;
    Token *tokens = lexer_scan("arr[i].ghor(3)", &count, &errors);
    assert(errors.count == 0);

    Parser p;
    parser_init(&p, tokens, count, &errors);
    Node *expr = parse_expression(&p);
    assert(errors.count == 0);
    assert(expr != NULL);
    assert(expr->type == N_PRECISION);
    assert(expr->as.precision.digits == 3);
    assert(expr->as.precision.value != NULL);
    assert(expr->as.precision.value->type == N_INDEX);

    tokens_free(tokens, count);
    err_free(&errors);
    ast_arena_free_all();
    printf("test_ghor_parse_index passed\n");
}

static void test_ghor_parse_deref(void) {
    ErrorList errors;
    err_init(&errors);
    int count = 0;
    Token *tokens = lexer_scan("p.erman().ghor(2)", &count, &errors);
    assert(errors.count == 0);

    Parser p;
    parser_init(&p, tokens, count, &errors);
    Node *expr = parse_expression(&p);
    assert(errors.count == 0);
    assert(expr != NULL);
    assert(expr->type == N_PRECISION);
    assert(expr->as.precision.digits == 2);
    assert(expr->as.precision.value != NULL);
    assert(expr->as.precision.value->type == N_DEREF);

    tokens_free(tokens, count);
    err_free(&errors);
    ast_arena_free_all();
    printf("test_ghor_parse_deref passed\n");
}

static void test_ghor_var_arg(void) {
    ErrorList errors;
    err_init(&errors);
    int count = 0;
    Token *tokens = lexer_scan("pi.ghor(n)", &count, &errors);
    assert(errors.count == 0);

    Parser p;
    parser_init(&p, tokens, count, &errors);
    parse_expression(&p);
    assert(errors.count > 0);

    char expected_msg[128];
    snprintf(expected_msg, sizeof(expected_msg), MSG_ERR_GHOR_ARG, 1);
    int found = 0;
    for (int i = 0; i < errors.count; i++) {
        if (strcmp(errors.items[i].message, expected_msg) == 0) {
            found = 1;
            break;
        }
    }
    assert(found);

    tokens_free(tokens, count);
    err_free(&errors);
    ast_arena_free_all();
    printf("test_ghor_var_arg passed\n");
}

static void test_ghor_keyword_as_name(void) {
    ErrorList errors;
    err_init(&errors);
    int count = 0;
    Token *tokens = lexer_scan("shongkha ghor = 1;", &count, &errors);
    assert(errors.count == 0);

    Parser p;
    parser_init(&p, tokens, count, &errors);
    parse_program(&p);
    assert(errors.count > 0);

    char expected_msg[128];
    snprintf(expected_msg, sizeof(expected_msg), MSG_ERR_KEYWORD_AS_NAME, 1, "ghor");
    int found = 0;
    for (int i = 0; i < errors.count; i++) {
        if (strcmp(errors.items[i].message, expected_msg) == 0) {
            found = 1;
            break;
        }
    }
    assert(found);

    tokens_free(tokens, count);
    err_free(&errors);
    ast_arena_free_all();
    printf("test_ghor_keyword_as_name passed\n");
}

static void test_ghor_suggest_collision(void) {
    assert(keyword_lookup("ghor") == T_PRECISION);
    const char *sugg = keyword_suggest("ghor");
    assert(sugg != NULL);
    assert(strcmp(sugg, "ghor") == 0);
    assert(strcmp(sugg, "okhor") != 0);
    assert(strcmp(sugg, "okkhor") != 0);
    printf("test_ghor_suggest_collision passed\n");
}

static void test_ghor_parse_neg(void) {
    ErrorList errors;
    err_init(&errors);
    int count = 0;
    Token *tokens = lexer_scan("pi.ghor(-1)", &count, &errors);
    assert(errors.count == 0);

    Parser p;
    parser_init(&p, tokens, count, &errors);
    Node *expr = parse_expression(&p);
    assert(errors.count == 0);
    assert(expr != NULL);
    assert(expr->type == N_PRECISION);
    assert(expr->as.precision.digits == -1);

    tokens_free(tokens, count);
    err_free(&errors);
    ast_arena_free_all();
    printf("test_ghor_parse_neg passed\n");
}

static void test_ghor_semantic_allowed(void) {
    const char *src =
        "kaj doshomik gor(doshomik a, doshomik b) {\n"
        "    ferot (a + b) / 2.0;\n"
        "}\n"
        "doshomik pi = 3.14159;\n"
        "dekhao(pi.ghor(2));\n"
        "dekhao(\"Pi = \", pi.ghor(4), \"\\n\");\n"
        "doshomik talika sorbochho(3) = {1.1, 2.2, 3.3};\n"
        "dekhao(talika[0].ghor(1));\n"
        "doshomik pointer p = pi.erthikana();\n"
        "dekhao(p.erman().ghor(3));\n"
        "dekhao(gor(10.0, 20.0).ghor(2));\n";

    ErrorList errors;
    err_init(&errors);
    int count = 0;
    Token *tokens = lexer_scan(src, &count, &errors);
    assert(errors.count == 0);

    ast_arena_reset();
    Parser p;
    parser_init(&p, tokens, count, &errors);
    Node *prog = parse_program(&p);
    assert(errors.count == 0);
    assert(prog != NULL);

    st_init();
    semantic_reset();
    semantic_analyze(prog, &errors);
    st_free();

    assert(errors.count == 0);

    tokens_free(tokens, count);
    err_free(&errors);
    ast_arena_free_all();
    printf("test_ghor_semantic_allowed passed\n");
}

static void test_ghor_semantic_rules(void) {
    const char *bad_type = "shongkha n = 5; dekhao(n.ghor(2));";
    const char *bad_range_hi = "doshomik x = 1.5; dekhao(x.ghor(18));";
    const char *bad_range_neg = "doshomik x = 1.5; dekhao(x.ghor(-1));";
    const char *bad_place_assign = "doshomik x = 1.5; doshomik y = x.ghor(2);";
    const char *bad_place_cond = "doshomik x = 1.5; jodi (x.ghor(2) > 1) { }";
    const char *bad_chain = "doshomik x = 1.5; dekhao(x.ghor(2).ghor(3));";

    struct {
        const char *src;
        const char *expected_msg;
    } cases[] = {
        { bad_type, "Line 1: \"ghor()\" shudhu \"doshomik\" er upor kaj kore." },
        { bad_range_hi, "Line 1: \"ghor()\" e 0 theke 17 er moddhe shongkha dao." },
        { bad_range_neg, "Line 1: \"ghor()\" e 0 theke 17 er moddhe shongkha dao." },
        { bad_place_assign, "Line 1: \"ghor()\" shudhu \"dekhao()\" er bhitore cholbe." },
        { bad_place_cond, "Line 1: \"ghor()\" shudhu \"dekhao()\" er bhitore cholbe." },
        { bad_chain, "Line 1: \"ghor()\" ekbar-i lekha jabe." },
    };

    for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
        ErrorList errors;
        err_init(&errors);
        int count = 0;
        Token *tokens = lexer_scan(cases[i].src, &count, &errors);
        assert(errors.count == 0);

        ast_arena_reset();
        Parser p;
        parser_init(&p, tokens, count, &errors);
        Node *prog = parse_program(&p);
        assert(errors.count == 0);
        assert(prog != NULL);

        st_init();
        semantic_reset();
        semantic_analyze(prog, &errors);
        st_free();

        assert(errors.count == 1);
        assert(strcmp(errors.items[0].message, cases[i].expected_msg) == 0);

        tokens_free(tokens, count);
        err_free(&errors);
        ast_arena_free_all();
    }
    printf("test_ghor_semantic_rules passed\n");
}

int main(void) {
    test_ghor_parse_digits();
    test_ghor_parse_zero();
    test_ghor_parse_neg();
    test_ghor_parse_index();
    test_ghor_parse_deref();
    test_ghor_var_arg();
    test_ghor_keyword_as_name();
    test_ghor_suggest_collision();
    test_ghor_semantic_allowed();
    test_ghor_semantic_rules();
    printf("All ghor unit tests passed.\n");
    return 0;
}
