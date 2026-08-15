#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "lexer.h"
#include "parser.h"
#include "ast.h"
#include "error.h"
#include "codegen.h"
#include "semantic.h"
#include "symtab.h"
#include "interp.h"
#include "json_out.h"
#include <time.h>
static const char *token_type_to_str(TokenType type) {
    switch (type) {
        case T_TYPE_INT: return "T_TYPE_INT";
        case T_TYPE_FLOAT: return "T_TYPE_FLOAT";
        case T_TYPE_STR: return "T_TYPE_STR";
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
        case T_INC: return "T_INC";
        case T_DEC: return "T_DEC";
        case T_PLUS_EQ: return "T_PLUS_EQ";
        case T_MINUS_EQ: return "T_MINUS_EQ";
        case T_STAR_EQ: return "T_STAR_EQ";
        case T_SLASH_EQ: return "T_SLASH_EQ";
        case T_MOD_EQ: return "T_MOD_EQ";
        case T_LBRACKET: return "T_LBRACKET";
        case T_RBRACKET: return "T_RBRACKET";
        case T_DOT: return "T_DOT";
        case T_LPAREN: return "T_LPAREN";
        case T_RPAREN: return "T_RPAREN";
        case T_LBRACE: return "T_LBRACE";
        case T_RBRACE: return "T_RBRACE";
        case T_SEMICOLON: return "T_SEMICOLON";
        case T_COMMA: return "T_COMMA";
        case T_EOF: return "T_EOF";
        default: return "T_UNKNOWN";
    }
}

void print_usage(const char *prog_name) {
    fprintf(stderr, "Usage: %s [--tokens|--ast|--run|--json] [--input \"token1 token2\"] <filename>\n",
           prog_name);
}

int main(int argc, char **argv) {
    if (argc < 2) {
        print_usage(argv[0]);
        return 1;
    }

    int         print_tokens = 0;
    int         print_ast    = 0;
    int         run_code     = 0;
    int         print_json   = 0;
    const char *filename     = NULL;
    const char *input_data   = "";   /* --input: token stream for nao() */

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--tokens") == 0) {
            print_tokens = 1;
        } else if (strcmp(argv[i], "--ast") == 0) {
            print_ast = 1;
        } else if (strcmp(argv[i], "--run") == 0) {
            run_code = 1;
        } else if (strcmp(argv[i], "--json") == 0) {
            print_json = 1;
        } else if (strcmp(argv[i], "--input") == 0) {
            /* --input takes the next argument as a whitespace-separated
             * token stream consumed by successive nao() calls. */
            if (i + 1 >= argc) {
                fprintf(stderr, "Error: --input requires an argument.\n");
                print_usage(argv[0]);
                return 1;
            }
            input_data = argv[++i];
        } else if (argv[i][0] == '-') {
            fprintf(stderr, "Unknown flag: %s\n", argv[i]);
            print_usage(argv[0]);
            return 1;
        } else {
            filename = argv[i];
        }
    }

    if (!filename) {
        fprintf(stderr, "Error: No filename provided.\n");
        print_usage(argv[0]);
        return 1;
    }

    FILE *f = fopen(filename, "rb");
    if (!f) {
        fprintf(stderr, "Error: Could not open file %s\n", filename);
        return 1;
    }

    fseek(f, 0, SEEK_END);
    long length = ftell(f);
    fseek(f, 0, SEEK_SET);

    char *buffer = malloc(length + 1);
    if (!buffer) {
        fprintf(stderr, "Error: Memory allocation failed\n");
        fclose(f);
        return 1;
    }

    size_t read_bytes = fread(buffer, 1, length, f);
    buffer[read_bytes] = '\0';
    fclose(f);
    
    int exit_code = 0;

    if (print_tokens) {
        ErrorList errors;
        err_init(&errors);

        int token_count = 0;
        Token *tokens = lexer_scan(buffer, &token_count, &errors);

        for (int i = 0; i < token_count; i++) {
            Token *t = &tokens[i];
            char pos[32];
            sprintf(pos, "%d:%d", t->line, t->col);
            
            if (t->type == T_NUMBER) {
                printf("%-7s %-15s %-10s (%f)\n", pos, token_type_to_str(t->type), t->lexeme, t->literal.num);
            } else if (t->type == T_STRING) {
                printf("%-7s %-15s %-10s (\"%s\")\n", pos, token_type_to_str(t->type), t->lexeme, t->literal.str);
            } else {
                printf("%-7s %-15s %s\n", pos, token_type_to_str(t->type), t->lexeme);
            }
        }

        if (errors.count > 0) {
            printf("--- errors (%d) ---\n", errors.count);
            for (int i = 0; i < errors.count; i++) {
                printf("%s\n", errors.items[i].message);
            }
            exit_code = 1;
        }

        tokens_free(tokens, token_count);
        err_free(&errors);
    }
    if (print_ast) {
        ErrorList errors;
        err_init(&errors);
        int token_count = 0;
        Token *tokens = lexer_scan(buffer, &token_count, &errors);

        ast_arena_reset();
        Parser parser;
        parser_init(&parser, tokens, token_count, &errors);
        Node *root = parse_program(&parser);

        st_init();
        if (root) {
            semantic_analyze(root, &errors);
        }

        char *tree_str = ast_to_string(root);
        printf("%s", tree_str);
        free(tree_str);

        if (errors.count > 0) {
            fprintf(stderr, "--- errors (%d) ---\n", errors.count);
            for (int i = 0; i < errors.count; i++) {
                fprintf(stderr, "%s\n", errors.items[i].message);
            }
            exit_code = 1;
        }

        st_free();
        ast_arena_free_all();
        tokens_free(tokens, token_count);
        err_free(&errors);
    }
    if (run_code) {
        ErrorList errors;
        err_init(&errors);
        int token_count = 0;
        Token *tokens = lexer_scan(buffer, &token_count, &errors);

        ast_arena_reset();
        Parser parser;
        parser_init(&parser, tokens, token_count, &errors);
        Node *root = parse_program(&parser);

        st_init();
        if (root) {
            semantic_analyze(root, &errors);
        }

        if (errors.count > 0) {
            fprintf(stderr, "--- errors (%d) ---\n", errors.count);
            for (int i = 0; i < errors.count; i++) {
                fprintf(stderr, "%s\n", errors.items[i].message);
                if (errors.items[i].suggestion) {
                    fprintf(stderr, "%s\n", errors.items[i].suggestion);
                }
            }
            exit_code = 1;
        } else {
            StrBuf out;
            sb_init(&out);
            if (root && root->type == N_PROGRAM) {
                interp_run(root, &out, &errors, input_data);
            }
            
            if (errors.count > 0) {
                fprintf(stderr, "--- errors (%d) ---\n", errors.count);
                for (int i = 0; i < errors.count; i++) {
                    fprintf(stderr, "%s\n", errors.items[i].message);
                }
                exit_code = 1;
            } else {
                char *out_str = sb_take(&out);
                if (out_str) {
                    printf("%s", out_str);
                    free(out_str);
                }
            }
            sb_free(&out);
        }

        st_free();
        ast_arena_free_all();
        tokens_free(tokens, token_count);
        err_free(&errors);
    }

    if (!print_tokens && !print_ast && !run_code && !print_json) {
        ErrorList errors;
        err_init(&errors);
        int token_count = 0;
        Token *tokens = lexer_scan(buffer, &token_count, &errors);

        ast_arena_reset();
        Parser parser;
        parser_init(&parser, tokens, token_count, &errors);
        Node *root = parse_program(&parser);

        st_init();
        if (root) {
            semantic_analyze(root, &errors);
        }

        if (errors.count > 0) {
            fprintf(stderr, "--- errors (%d) ---\n", errors.count);
            for (int i = 0; i < errors.count; i++) {
                fprintf(stderr, "%s\n", errors.items[i].message);
                if (errors.items[i].suggestion) {
                    fprintf(stderr, "%s\n", errors.items[i].suggestion);
                }
            }
            exit_code = 1;
        } else {
            StrBuf out;
            sb_init(&out);
            if (root && root->type == N_PROGRAM) {
                codegen_program(&out, root);
            }
            char *c_code = sb_take(&out);
            printf("%s", c_code);
            free(c_code);
            sb_free(&out);
        }

        st_free();
        ast_arena_free_all();
        tokens_free(tokens, token_count);
        err_free(&errors);
    }
    
    if (print_json) {
        CompilerTimings timings = {0};
        clock_t start, end;
        
        ErrorList errors;
        err_init(&errors);
        
        start = clock();
        int token_count = 0;
        Token *tokens = lexer_scan(buffer, &token_count, &errors);
        end = clock();
        timings.lex_ms = ((double)(end - start)) / CLOCKS_PER_SEC * 1000.0;
        
        start = clock();
        ast_arena_reset();
        Parser parser;
        parser_init(&parser, tokens, token_count, &errors);
        Node *root = parse_program(&parser);
        end = clock();
        timings.parse_ms = ((double)(end - start)) / CLOCKS_PER_SEC * 1000.0;
        
        start = clock();
        st_init();
        if (root) {
            semantic_analyze(root, &errors);
        }
        end = clock();
        timings.semantic_ms = ((double)(end - start)) / CLOCKS_PER_SEC * 1000.0;
        
        char *ast_str = ast_to_string(root);
        
        StrBuf c_code_buf;
        sb_init(&c_code_buf);
        char *c_code = NULL;
        
        start = clock();
        if (errors.count == 0 && root && root->type == N_PROGRAM) {
            codegen_program(&c_code_buf, root);
            c_code = sb_take(&c_code_buf);
        }
        end = clock();
        timings.codegen_ms = ((double)(end - start)) / CLOCKS_PER_SEC * 1000.0;
        
        char *json_output = generate_json_output(
            errors.count == 0,
            c_code ? c_code : "",
            "",
            &errors,
            tokens,
            token_count,
            ast_str ? ast_str : "",
            &timings
        );
        
        printf("%s", json_output);
        
        free(json_output);
        if (c_code) free(c_code);
        if (ast_str) free(ast_str);
        sb_free(&c_code_buf);
        
        if (errors.count > 0) exit_code = 1;
        
        st_free();
        ast_arena_free_all();
        tokens_free(tokens, token_count);
        err_free(&errors);
    }

    free(buffer);
    return exit_code;
}



