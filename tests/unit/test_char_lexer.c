#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include "lexer.h"
#include "error.h"
#include "token.h"
#include "messages.h"

static void test_single_char(void) {
    ErrorList errors;
    err_init(&errors);
    int count = 0;
    Token *tokens = lexer_scan("'A'", &count, &errors);

    assert(errors.count == 0);
    assert(count == 2); /* 'A' and EOF */
    assert(tokens[0].type == T_CHAR_LIT);
    assert(tokens[0].literal.ch == 65);
    assert(tokens[0].col == 1);
    assert(tokens[0].line == 1);
    assert(strcmp(tokens[0].lexeme, "'A'") == 0);

    tokens_free(tokens, count);
    err_free(&errors);
    printf("test_single_char passed\n");
}

static void test_escapes(void) {
    ErrorList errors;
    err_init(&errors);
    int count = 0;
    const char *src = "'\\n' '\\t' '\\r' '\\\\' '\\'' '\\0'";
    Token *tokens = lexer_scan(src, &count, &errors);

    assert(errors.count == 0);
    assert(count == 7); /* 6 char literals + EOF */

    assert(tokens[0].type == T_CHAR_LIT && tokens[0].literal.ch == 10);
    assert(tokens[1].type == T_CHAR_LIT && tokens[1].literal.ch == 9);
    assert(tokens[2].type == T_CHAR_LIT && tokens[2].literal.ch == 13);
    assert(tokens[3].type == T_CHAR_LIT && tokens[3].literal.ch == 92);
    assert(tokens[4].type == T_CHAR_LIT && tokens[4].literal.ch == 39);
    assert(tokens[5].type == T_CHAR_LIT && tokens[5].literal.ch == 0);

    tokens_free(tokens, count);
    err_free(&errors);
    printf("test_escapes passed\n");
}

static void test_empty_char(void) {
    ErrorList errors;
    err_init(&errors);
    int count = 0;
    Token *tokens = lexer_scan("''", &count, &errors);

    assert(errors.count == 1);
    char expected_msg[128];
    snprintf(expected_msg, sizeof(expected_msg), MSG_ERR_CHAR_EMPTY, 1);
    assert(strcmp(errors.items[0].message, expected_msg) == 0);
    assert(errors.items[0].col == 1);
    assert(count == 1); /* only EOF */

    tokens_free(tokens, count);
    err_free(&errors);
    printf("test_empty_char passed\n");
}

static void test_too_long(void) {
    ErrorList errors;
    err_init(&errors);
    int count = 0;
    Token *tokens = lexer_scan("'ab'", &count, &errors);

    assert(errors.count == 1);
    char expected_msg[128];
    snprintf(expected_msg, sizeof(expected_msg), MSG_ERR_CHAR_TOO_LONG, 1);
    assert(strcmp(errors.items[0].message, expected_msg) == 0);
    assert(errors.items[0].suggestion != NULL);
    assert(strcmp(errors.items[0].suggestion, MSG_SUGGEST_CHAR_TOO_LONG) == 0);
    assert(errors.items[0].col == 1);
    assert(count == 1); /* only EOF */

    tokens_free(tokens, count);
    err_free(&errors);
    printf("test_too_long passed\n");
}

static void test_bad_escape(void) {
    ErrorList errors;
    err_init(&errors);
    int count = 0;
    Token *tokens = lexer_scan("'\\q'", &count, &errors);

    assert(errors.count == 1);
    char expected_msg[128];
    snprintf(expected_msg, sizeof(expected_msg), MSG_ERR_BAD_ESCAPE, 1, 'q');
    assert(strcmp(errors.items[0].message, expected_msg) == 0);
    assert(errors.items[0].suggestion != NULL);
    assert(strcmp(errors.items[0].suggestion, MSG_SUGGEST_BAD_ESCAPE) == 0);
    assert(errors.items[0].col == 1);
    assert(count == 1); /* only EOF */

    tokens_free(tokens, count);
    err_free(&errors);
    printf("test_bad_escape passed\n");
}

static void test_unterminated(void) {
    ErrorList errors;
    err_init(&errors);
    int count = 0;
    const char *src = "'a\nshongkha y = 1;";
    Token *tokens = lexer_scan(src, &count, &errors);

    assert(errors.count == 1);
    char expected_msg[128];
    snprintf(expected_msg, sizeof(expected_msg), MSG_ERR_CHAR_UNTERM, 1);
    assert(strcmp(errors.items[0].message, expected_msg) == 0);
    assert(errors.items[0].line == 1);
    assert(errors.items[0].col == 1);

    /* Second line must still lex properly */
    assert(count == 6); /* shongkha, y, =, 1, ;, EOF */
    assert(tokens[0].type == T_TYPE_INT && tokens[0].line == 2);
    assert(tokens[1].type == T_IDENT && tokens[1].line == 2);
    assert(tokens[2].type == T_ASSIGN && tokens[2].line == 2);
    assert(tokens[3].type == T_NUMBER && tokens[3].line == 2);
    assert(tokens[4].type == T_SEMICOLON && tokens[4].line == 2);
    assert(tokens[5].type == T_EOF);

    tokens_free(tokens, count);
    err_free(&errors);
    printf("test_unterminated passed\n");
}

static void test_string_escape(void) {
    ErrorList errors;
    err_init(&errors);
    int count = 0;
    Token *tokens = lexer_scan("\"a\\'b\"", &count, &errors);

    assert(errors.count == 0);
    assert(count == 2); /* T_STRING + EOF */
    assert(tokens[0].type == T_STRING);
    assert(tokens[0].literal.str != NULL);
    assert(strcmp(tokens[0].literal.str, "a'b") == 0);

    tokens_free(tokens, count);
    err_free(&errors);
    printf("test_string_escape passed\n");
}

int main(void) {
    test_single_char();
    test_escapes();
    test_empty_char();
    test_too_long();
    test_bad_escape();
    test_unterminated();
    test_string_escape();
    printf("All char lexer unit tests passed.\n");
    return 0;
}

