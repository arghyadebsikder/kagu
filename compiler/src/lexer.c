#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include "lexer.h"
#include "strbuf.h"
#include "keywords.h"
#include "messages.h"

static int is_digit(char c) {
    return c >= '0' && c <= '9';
}

static int is_alpha(char c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_';
}

static int is_alphanumeric(char c) {
    return is_alpha(c) || is_digit(c);
}

static int decode_escape(char esc, char *out) {
    switch (esc) {
        case 'n': *out = '\n'; return 1;
        case 't': *out = '\t'; return 1;
        case 'r': *out = '\r'; return 1;
        case '\\': *out = '\\'; return 1;
        case '\'': *out = '\''; return 1;
        case '"': *out = '"'; return 1;
        case '0': *out = '\0'; return 1;
        default: return 0;
    }
}

static void init(Lexer *l, const char *src, ErrorList *errors) {
    l->src = src;
    l->start = 0;
    l->current = 0;
    l->line = 1;
    l->col = 1;
    l->errors = errors;
}

static int at_end(Lexer *l) {
    return l->src[l->current] == '\0';
}

static char advance(Lexer *l) {
    char c = l->src[l->current];
    l->current++;
    l->col++;
    return c;
}

static char peek(Lexer *l) {
    return l->src[l->current];
}

static char peek_next(Lexer *l) {
    if (at_end(l)) return '\0';
    return l->src[l->current + 1];
}

static int match(Lexer *l, char expected) {
    if (at_end(l)) return 0;
    if (l->src[l->current] != expected) return 0;
    l->current++;
    l->col++;
    return 1;
}

static Token make_token(Lexer *l, TokenType type) {
    Token t;
    t.type = type;
    t.line = l->line;
    t.col = l->col - (l->current - l->start);

    int length = l->current - l->start;
    t.lexeme = malloc(length + 1);
    memcpy(t.lexeme, l->src + l->start, length);
    t.lexeme[length] = '\0';
    
    if (type == T_NUMBER) {
        t.literal.num = 0.0;
    } else if (type == T_CHAR_LIT) {
        t.literal.ch = 0;
    } else {
        t.literal.str = NULL;
    }
    
    return t;
}

static void skip_whitespace_and_comments(Lexer *l) {
    while (1) {
        char c = peek(l);
        switch (c) {
            case ' ':
            case '\r':
            case '\t':
                advance(l);
                break;
            case '\n':
                l->line++;
                advance(l);
                l->col = 1; /* Reset column */
                break;
            case '/':
                if (peek_next(l) == '/') {
                    while (peek(l) != '\n' && !at_end(l)) advance(l);
                } else {
                    return;
                }
                break;
            default:
                return;
        }
    }
}

Token *lexer_scan(const char *src, int *out_count, ErrorList *errors) {
    Lexer lexer;
    init(&lexer, src, errors);

    int cap = 64;
    int count = 0;
    Token *tokens = malloc(cap * sizeof(Token));

    while (!at_end(&lexer)) {
        skip_whitespace_and_comments(&lexer);
        if (at_end(&lexer)) break;

        lexer.start = lexer.current;
        char c = advance(&lexer);

        Token t;
        int added = 0;

        int start_col = lexer.col - (lexer.current - lexer.start);

        if (is_digit(c)) {
            while (is_digit(peek(&lexer))) {
                advance(&lexer);
            }
            if (peek(&lexer) == '.') {
                if (is_digit(peek_next(&lexer))) {
                    advance(&lexer); /* Consume '.' */
                    while (is_digit(peek(&lexer))) {
                        advance(&lexer);
                    }
                    t = make_token(&lexer, T_NUMBER);
                    t.literal.num = strtod(lexer.src + lexer.start, NULL);
                    added = 1;
                } else {
                    advance(&lexer); /* Consume '.' */
                    err_addf(errors, E_LEXICAL, lexer.line, start_col, "Oboidho number literal.");
                }
            } else {
                t = make_token(&lexer, T_NUMBER);
                t.literal.num = strtod(lexer.src + lexer.start, NULL);
                added = 1;
            }
        } else if (c == '.') {
            if (is_digit(peek(&lexer))) {
                while (is_digit(peek(&lexer))) {
                    advance(&lexer);
                }
                err_addf(errors, E_LEXICAL, lexer.line, start_col, "Oboidho number literal.");
            } else {
                t = make_token(&lexer, T_DOT);
                added = 1;
            }
        } else if (c == '"') {
            int string_line = lexer.line;
            int string_col = start_col;
            StrBuf buf;
            sb_init(&buf);
            int has_error = 0;

            while (peek(&lexer) != '"' && !at_end(&lexer)) {
                if (peek(&lexer) == '\\') {
                    advance(&lexer);
                    if (at_end(&lexer)) break;
                    char esc = advance(&lexer);
                    char decoded = 0;
                    if (decode_escape(esc, &decoded)) {
                        sb_append_char(&buf, decoded);
                    } else {
                        char msg[256];
                        snprintf(msg, sizeof(msg), MSG_ERR_BAD_ESCAPE, lexer.line, esc);
                        err_add_hint(errors, E_LEXICAL, lexer.line, start_col, msg, MSG_SUGGEST_BAD_ESCAPE);
                        has_error = 1;
                    }
                } else {
                    char c_str = advance(&lexer);
                    if (c_str == '\n') {
                        lexer.line++;
                        lexer.col = 1;
                    }
                    sb_append_char(&buf, c_str);
                }
            }

            if (at_end(&lexer)) {
                err_addf(errors, E_LEXICAL, string_line, string_col, "Line %d: string er ses e \" nai.", string_line);
                sb_free(&buf);
                continue;
            }

            /* consume closing quote */
            advance(&lexer);

            if (!has_error) {
                t = make_token(&lexer, T_STRING);
                t.literal.str = sb_take(&buf);
                added = 1;
            } else {
                sb_free(&buf);
            }
        } else if (c == '\'') {
            int char_line = lexer.line;
            int char_col = start_col;
            int char_count = 0;
            char decoded_val = 0;
            int has_bad_escape = 0;
            char bad_esc = 0;

            while (peek(&lexer) != '\'' && peek(&lexer) != '\n' && !at_end(&lexer)) {
                if (peek(&lexer) == '\\') {
                    advance(&lexer);
                    if (peek(&lexer) == '\n' || at_end(&lexer)) {
                        break;
                    }
                    char esc = advance(&lexer);
                    char decoded = 0;
                    if (decode_escape(esc, &decoded)) {
                        if (char_count == 0) {
                            decoded_val = decoded;
                        }
                        char_count++;
                    } else {
                        if (!has_bad_escape) {
                            has_bad_escape = 1;
                            bad_esc = esc;
                        }
                        char_count++;
                    }
                } else {
                    char ch = advance(&lexer);
                    if (char_count == 0) {
                        decoded_val = ch;
                    }
                    char_count++;
                }
            }

            if (peek(&lexer) == '\'') {
                /* Consume closing quote */
                advance(&lexer);

                if (has_bad_escape) {
                    char msg[256];
                    snprintf(msg, sizeof(msg), MSG_ERR_BAD_ESCAPE, char_line, bad_esc);
                    err_add_hint(errors, E_LEXICAL, char_line, char_col, msg, MSG_SUGGEST_BAD_ESCAPE);
                } else if (char_count == 0) {
                    char msg[256];
                    snprintf(msg, sizeof(msg), MSG_ERR_CHAR_EMPTY, char_line);
                    err_add(errors, E_LEXICAL, char_line, char_col, msg);
                } else if (char_count > 1) {
                    char msg[256];
                    snprintf(msg, sizeof(msg), MSG_ERR_CHAR_TOO_LONG, char_line);
                    err_add_hint(errors, E_LEXICAL, char_line, char_col, msg, MSG_SUGGEST_CHAR_TOO_LONG);
                } else {
                    t = make_token(&lexer, T_CHAR_LIT);
                    t.literal.ch = (int)(unsigned char)decoded_val;
                    added = 1;
                }
            } else {
                /* Unterminated character literal: stops at newline or EOF */
                char msg[256];
                snprintf(msg, sizeof(msg), MSG_ERR_CHAR_UNTERM, char_line);
                err_add(errors, E_LEXICAL, char_line, char_col, msg);
            }
        } else if (is_alpha(c)) {
            while (is_alphanumeric(peek(&lexer))) {
                advance(&lexer);
            }
            int length = lexer.current - lexer.start;
            char *text = malloc(length + 1);
            memcpy(text, lexer.src + lexer.start, length);
            text[length] = '\0';
            TokenType type = keyword_lookup(text);
            free(text);
            t = make_token(&lexer, type);
            added = 1;
        } else {
            switch (c) {
                case '{': t = make_token(&lexer, T_LBRACE); added = 1; break;
                case '}': t = make_token(&lexer, T_RBRACE); added = 1; break;
                case '(': t = make_token(&lexer, T_LPAREN); added = 1; break;
                case ')': t = make_token(&lexer, T_RPAREN); added = 1; break;
                case '[': t = make_token(&lexer, T_LBRACKET); added = 1; break;
                case ']': t = make_token(&lexer, T_RBRACKET); added = 1; break;
                case '+':
                    if (match(&lexer, '+')) {
                        t = make_token(&lexer, T_INC);
                    } else if (match(&lexer, '=')) {
                        t = make_token(&lexer, T_PLUS_EQ);
                    } else {
                        t = make_token(&lexer, T_PLUS);
                    }
                    added = 1; break;
                case '-':
                    if (match(&lexer, '-')) {
                        t = make_token(&lexer, T_DEC);
                    } else if (match(&lexer, '=')) {
                        t = make_token(&lexer, T_MINUS_EQ);
                    } else {
                        t = make_token(&lexer, T_MINUS);
                    }
                    added = 1; break;
                case '*':
                    t = make_token(&lexer, match(&lexer, '=') ? T_STAR_EQ : T_STAR);
                    added = 1; break;
                case '/':
                    t = make_token(&lexer, match(&lexer, '=') ? T_SLASH_EQ : T_SLASH);
                    added = 1; break;
                case '%':
                    t = make_token(&lexer, match(&lexer, '=') ? T_MOD_EQ : T_MOD);
                    added = 1; break;
                case ';': t = make_token(&lexer, T_SEMICOLON); added = 1; break;
                case ',': t = make_token(&lexer, T_COMMA); added = 1; break;
                case '=':
                    t = make_token(&lexer, match(&lexer, '=') ? T_EQ : T_ASSIGN);
                    added = 1; break;
                case '!':
                    t = make_token(&lexer, match(&lexer, '=') ? T_NEQ : T_BANG);
                    added = 1; break;
                case '<':
                    t = make_token(&lexer, match(&lexer, '=') ? T_LTE : T_LT);
                    added = 1; break;
                case '>':
                    t = make_token(&lexer, match(&lexer, '=') ? T_GTE : T_GT);
                    added = 1; break;
                case '&':
                    if (match(&lexer, '&')) {
                        t = make_token(&lexer, T_AND);
                        added = 1;
                    } else {
                        err_addf(errors, E_LEXICAL, lexer.line, start_col, "Line %d: \"&\" eka boshe na, \"&&\" hobe.", lexer.line);
                    }
                    break;
                case '|':
                    if (match(&lexer, '|')) {
                        t = make_token(&lexer, T_OR);
                        added = 1;
                    } else {
                        err_addf(errors, E_LEXICAL, lexer.line, start_col, "Line %d: \"|\" eka boshe na, \"||\" hobe.", lexer.line);
                    }
                    break;
                default:
                    err_addf(errors, E_LEXICAL, lexer.line, start_col, "Line %d: Ochena character '%c'.", lexer.line, c);
                    break;
            }
        }

        if (added) {
            if (count >= cap - 1) { /* Leave room for EOF */
                cap *= 2;
                tokens = realloc(tokens, cap * sizeof(Token));
            }
            tokens[count++] = t;
        }
    }

    /* Add EOF */
    lexer.start = lexer.current;
    Token eof_token = make_token(&lexer, T_EOF);
    tokens[count++] = eof_token;

    *out_count = count;
    return tokens;
}

void tokens_free(Token *tokens, int count) {
    for (int i = 0; i < count; i++) {
        if (tokens[i].lexeme) {
            free(tokens[i].lexeme);
        }
        if (tokens[i].type == T_STRING && tokens[i].literal.str != NULL) {
            free(tokens[i].literal.str);
        }
    }
    free(tokens);
}

