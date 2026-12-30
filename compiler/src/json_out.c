/* KEEP IN SYNC WITH web/js/types.js */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "json_out.h"
#include "strbuf.h"

static const char *token_type_to_str(TokenType type) {
    switch (type) {
        case T_TYPE_INT: return "T_TYPE_INT";
        case T_TYPE_FLOAT: return "T_TYPE_FLOAT";
        case T_TYPE_STR: return "T_TYPE_STR";
        case T_TYPE_CHAR: return "T_TYPE_CHAR";
        case T_PRINT: return "T_PRINT";
        case T_INPUT: return "T_INPUT";
        case T_IF: return "T_IF";
        case T_ELSE: return "T_ELSE";
        case T_WHILE: return "T_WHILE";
        case T_FOR: return "T_FOR";
        case T_FUNC: return "T_FUNC";
        case T_RETURN: return "T_RETURN";
        case T_BREAK: return "T_BREAK";
        case T_TRUE: return "T_TRUE";
        case T_FALSE: return "T_FALSE";
        case T_IDENT: return "T_IDENT";
        case T_NUMBER: return "T_NUMBER";
        case T_STRING: return "T_STRING";
        case T_CHAR_LIT: return "T_CHAR_LIT";
        case T_PLUS: return "T_PLUS";
        case T_MINUS: return "T_MINUS";
        case T_STAR: return "T_STAR";
        case T_SLASH: return "T_SLASH";
        case T_MOD: return "T_MOD";
        case T_ASSIGN: return "T_ASSIGN";
        case T_EQ: return "T_EQ";
        case T_NEQ: return "T_NEQ";
        case T_LT: return "T_LT";
        case T_LTE: return "T_LTE";
        case T_GT: return "T_GT";
        case T_GTE: return "T_GTE";
        case T_AND: return "T_AND";
        case T_OR: return "T_OR";
        case T_BANG: return "T_BANG";
        case T_LPAREN: return "T_LPAREN";
        case T_RPAREN: return "T_RPAREN";
        case T_LBRACE: return "T_LBRACE";
        case T_RBRACE: return "T_RBRACE";
        case T_SEMICOLON: return "T_SEMICOLON";
        case T_COMMA: return "T_COMMA";
        case T_LENGTH: return "T_LENGTH";
        case T_PRECISION: return "T_PRECISION";
        case T_EOF: return "T_EOF";
        default: return "T_UNKNOWN";
    }
}

static const char *error_kind_to_str(ErrorKind k) {
    switch(k) {
        case E_LEXICAL: return "lexical";
        case E_SYNTAX: return "syntax";
        case E_SEMANTIC: return "semantic";
        case E_RUNTIME: return "runtime";
        default: return "unknown";
    }
}

char *generate_json_output(
    int ok,
    const char *c_code,
    const char *output,
    const ErrorList *errors,
    const Token *tokens,
    int token_count,
    const char *ast_str,
    const CompilerTimings *timings
) {
    StrBuf sb;
    sb_init(&sb);
    
    sb_append(&sb, "{\n");
    sb_appendf(&sb, "  \"ok\": %s,\n", ok ? "true" : "false");
    
    sb_append(&sb, "  \"c_code\": \"");
    if (c_code) sb_append_escaped(&sb, c_code);
    sb_append(&sb, "\",\n");
    
    sb_append(&sb, "  \"output\": \"");
    if (output) sb_append_escaped(&sb, output);
    sb_append(&sb, "\",\n");
    
    sb_append(&sb, "  \"errors\": [\n");
    if (errors) {
        for (int i = 0; i < errors->count; i++) {
            sb_append(&sb, "    {\n");
            sb_appendf(&sb, "      \"kind\": \"%s\",\n", error_kind_to_str(errors->items[i].kind));
            sb_appendf(&sb, "      \"line\": %d,\n", errors->items[i].line);
            sb_appendf(&sb, "      \"col\": %d,\n", errors->items[i].col);
            sb_append(&sb, "      \"message\": \"");
            if (errors->items[i].message) sb_append_escaped(&sb, errors->items[i].message);
            sb_append(&sb, "\",\n");
            sb_append(&sb, "      \"suggestion\": ");
            if (errors->items[i].suggestion) {
                sb_append(&sb, "\"");
                sb_append_escaped(&sb, errors->items[i].suggestion);
                sb_append(&sb, "\"\n");
            } else {
                sb_append(&sb, "null\n");
            }
            sb_append(&sb, "    }");
            if (i < errors->count - 1) sb_append(&sb, ",");
            sb_append(&sb, "\n");
        }
    }
    sb_append(&sb, "  ],\n");
    
    sb_append(&sb, "  \"tokens\": [\n");
    if (tokens) {
        for (int i = 0; i < token_count; i++) {
            sb_append(&sb, "    {\n");
            sb_appendf(&sb, "      \"type\": \"%s\",\n", token_type_to_str(tokens[i].type));
            sb_append(&sb, "      \"lexeme\": \"");
            if (tokens[i].lexeme) sb_append_escaped(&sb, tokens[i].lexeme);
            sb_append(&sb, "\",\n");
            sb_appendf(&sb, "      \"line\": %d,\n", tokens[i].line);
            sb_appendf(&sb, "      \"col\": %d\n", tokens[i].col);
            sb_append(&sb, "    }");
            if (i < token_count - 1) sb_append(&sb, ",");
            sb_append(&sb, "\n");
        }
    }
    sb_append(&sb, "  ],\n");
    
    sb_append(&sb, "  \"ast\": \"");
    if (ast_str) sb_append_escaped(&sb, ast_str);
    sb_append(&sb, "\",\n");
    
    sb_append(&sb, "  \"timing_ms\": {\n");
    if (timings) {
        sb_appendf(&sb, "    \"lex\": %.2f,\n", timings->lex_ms);
        sb_appendf(&sb, "    \"parse\": %.2f,\n", timings->parse_ms);
        sb_appendf(&sb, "    \"semantic\": %.2f,\n", timings->semantic_ms);
        sb_appendf(&sb, "    \"codegen\": %.2f\n", timings->codegen_ms);
    } else {
        sb_append(&sb, "    \"lex\": 0,\n");
        sb_append(&sb, "    \"parse\": 0,\n");
        sb_append(&sb, "    \"semantic\": 0,\n");
        sb_append(&sb, "    \"codegen\": 0\n");
    }
    sb_append(&sb, "  }\n");
    
    sb_append(&sb, "}\n");
    
    return sb_take(&sb);
}
