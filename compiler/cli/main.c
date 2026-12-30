#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "lexer.h"
#include "parser.h"
#include "ast.h"
#include "error.h"
#include "codegen.h"
#include "semantic.h"
#include "symtab.h"
#include "interp.h"
#include "json_out.h"
#include "report.h"
#include "cc_detect.h"
#include "run.h"

#ifdef _WIN32
#include <io.h>
#define ISATTY(fd) _isatty(fd)
#else
#include <unistd.h>
#define ISATTY(fd) isatty(fd)
#endif

static char *read_all_stdin(void) {
    StrBuf sb;
    sb_init(&sb);
    char buf[1024];
    size_t n;
    while ((n = fread(buf, 1, sizeof(buf) - 1, stdin)) > 0) {
        buf[n] = '\0';
        sb_append(&sb, buf);
    }
    return sb_take(&sb);
}

static int ast_has_input(Node *node) {
    if (!node) return 0;
    if (node->type == N_INPUT) return 1;
    switch (node->type) {
        case N_PROGRAM:
            for (int i = 0; i < node->as.program.count; i++) {
                if (ast_has_input(node->as.program.items[i])) return 1;
            }
            break;
        case N_BLOCK:
            for (int i = 0; i < node->as.block.count; i++) {
                if (ast_has_input(node->as.block.items[i])) return 1;
            }
            break;
        case N_FUNC_DECL:
            return ast_has_input(node->as.func_decl.body);
        case N_IF:
            if (ast_has_input(node->as.if_stmt.then_b)) return 1;
            if (ast_has_input(node->as.if_stmt.else_b)) return 1;
            break;
        case N_WHILE:
            return ast_has_input(node->as.while_stmt.body);
        case N_FOR:
            if (ast_has_input(node->as.for_stmt.init)) return 1;
            if (ast_has_input(node->as.for_stmt.body)) return 1;
            break;
        default:
            break;
    }
    return 0;
}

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
        case T_ARRSIZE: return "T_ARRSIZE";
        case T_POINTER: return "T_POINTER";
        case T_ADDR: return "T_ADDR";
        case T_DEREF: return "T_DEREF";
        case T_NULL: return "T_NULL";
        case T_LENGTH: return "T_LENGTH";
        case T_PRECISION: return "T_PRECISION";
        case T_EOF: return "T_EOF";
        default: return "T_UNKNOWN";
    }
}

static void print_general_help(FILE *out) {
    fprintf(out,
        "kagu — BNLang compiler and toolchain (v2.1)\n\n"
        "Usage:\n"
        "  kagu <subcommand> [flags] [file.bnl]\n\n"
        "Subcommands:\n"
        "  run      Compile with system C compiler and run\n"
        "  build    Produce an executable binary\n"
        "  c        Emit generated C code\n"
        "  check    Check for syntax and semantic errors\n"
        "  tokens   Print lexical token stream\n"
        "  ast      Print abstract syntax tree\n"
        "  json     Print compiler output in JSON format\n"
        "  doctor   Check C compiler installation\n"
        "  version  Print version information\n"
        "  help     Print help for a subcommand\n\n"
        "Flags:\n"
        "  -o <path>   Output file path\n"
        "  --keep      Keep temporary intermediate files\n"
        "  --interp    Execute with the tree-walking interpreter\n"
        "  --verbose   Print verbose diagnostic messages\n"
        "  --no-color  Disable ANSI color escape sequences\n");
}

static void print_subcommands_list(FILE *out) {
    fprintf(out,
        "Valid subcommands:\n"
        "  run, build, c, check, tokens, ast, json, doctor, version, help\n\n"
        "Run 'kagu help <subcommand>' for details on a specific subcommand.\n");
}

static int print_subcommand_help(const char *cmd, FILE *out) {
    if (strcmp(cmd, "run") == 0) {
        fprintf(out,
            "Usage: kagu run [flags] <file.bnl>\n\n"
            "Compile the BNLang source with the system C compiler and run it.\n\n"
            "Flags:\n"
            "  --interp    Run with the built-in interpreter instead of system C compiler\n"
            "  --keep      Keep temporary generated C files\n"
            "  --verbose   Print C compiler invocation and diagnostic output\n"
            "  --no-color  Disable ANSI color in error messages\n");
        return 0;
    }
    if (strcmp(cmd, "build") == 0) {
        fprintf(out,
            "Usage: kagu build [flags] <file.bnl>\n\n"
            "Compile the BNLang source and produce a native executable binary.\n\n"
            "Flags:\n"
            "  -o <path>   Output binary path (default: <filename> without .bnl)\n"
            "  --keep      Keep temporary generated C files\n"
            "  --verbose   Print C compiler invocation and diagnostic output\n"
            "  --no-color  Disable ANSI color in error messages\n");
        return 0;
    }
    if (strcmp(cmd, "c") == 0) {
        fprintf(out,
            "Usage: kagu c [flags] <file.bnl>\n\n"
            "Emit standard C source code for the given BNLang program.\n\n"
            "Flags:\n"
            "  -o <path>   Write output to <path> instead of stdout\n"
            "  --no-color  Disable ANSI color in error messages\n");
        return 0;
    }
    if (strcmp(cmd, "check") == 0) {
        fprintf(out,
            "Usage: kagu check [flags] <file.bnl>\n\n"
            "Check the BNLang program for lexical, syntax, and semantic errors.\n"
            "Outputs error diagnostics to stderr; produces no output on success.\n\n"
            "Flags:\n"
            "  --no-color  Disable ANSI color in error messages\n");
        return 0;
    }
    if (strcmp(cmd, "tokens") == 0) {
        fprintf(out,
            "Usage: kagu tokens [flags] <file.bnl>\n\n"
            "Print the token list produced by the lexical analyzer.\n\n"
            "Flags:\n"
            "  --no-color  Disable ANSI color in error messages\n");
        return 0;
    }
    if (strcmp(cmd, "ast") == 0) {
        fprintf(out,
            "Usage: kagu ast [flags] <file.bnl>\n\n"
            "Print the abstract syntax tree after parsing and semantic analysis.\n\n"
            "Flags:\n"
            "  --no-color  Disable ANSI color in error messages\n");
        return 0;
    }
    if (strcmp(cmd, "json") == 0) {
        fprintf(out,
            "Usage: kagu json [flags] <file.bnl>\n\n"
            "Print the complete compiler result as JSON.\n\n"
            "Flags:\n"
            "  --no-color  Disable ANSI color in error messages\n");
        return 0;
    }
    if (strcmp(cmd, "doctor") == 0) {
        fprintf(out,
            "Usage: kagu doctor\n\n"
            "Diagnose the toolchain environment and locate an installed C compiler.\n");
        return 0;
    }
    if (strcmp(cmd, "version") == 0) {
        fprintf(out,
            "Usage: kagu version\n\n"
            "Print BNLang and kagu toolchain version.\n");
        return 0;
    }
    if (strcmp(cmd, "help") == 0) {
        fprintf(out,
            "Usage: kagu help [subcommand]\n\n"
            "Print general help or detailed help for a specific subcommand.\n");
        return 0;
    }

    fprintf(stderr, "kagu: unknown subcommand '%s'\n\n", cmd);
    print_subcommands_list(stderr);
    return 2;
}

static int has_bnl_ext(const char *path) {
    if (!path) return 0;
    size_t len = strlen(path);
    if (len < 4) return 0;
    return (strcmp(path + len - 4, ".bnl") == 0);
}

static int is_known_subcommand(const char *name) {
    if (!name) return 0;
    return (strcmp(name, "run") == 0 ||
            strcmp(name, "build") == 0 ||
            strcmp(name, "c") == 0 ||
            strcmp(name, "check") == 0 ||
            strcmp(name, "tokens") == 0 ||
            strcmp(name, "ast") == 0 ||
            strcmp(name, "json") == 0 ||
            strcmp(name, "doctor") == 0 ||
            strcmp(name, "version") == 0 ||
            strcmp(name, "help") == 0);
}

static char *read_source_file(const char *filename) {
    if (!has_bnl_ext(filename)) {
        report_err_wrong_ext();
        return NULL;
    }

    FILE *f = fopen(filename, "rb");
    if (!f) {
        report_err_file_not_found(filename);
        return NULL;
    }

    fseek(f, 0, SEEK_END);
    long length = ftell(f);
    fseek(f, 0, SEEK_SET);

    char *buffer = malloc(length + 1);
    if (!buffer) {
        fprintf(stderr, "kagu: memory allocation failed\n");
        fclose(f);
        return NULL;
    }

    size_t read_bytes = fread(buffer, 1, length, f);
    buffer[read_bytes] = '\0';
    fclose(f);
    return buffer;
}

int main(int argc, char **argv) {
    if (argc < 2) {
        print_general_help(stderr);
        return 2;
    }

    const char *subcmd = NULL;
    const char *filename = NULL;
    const char *out_path = NULL;
    const char *input_data = "";
    int no_color = 0;
    int keep_temp = 0;
    int interp_mode = 0;
    int verbose = 0;

    /* Detect legacy invocation name (e.g. bnlangc) */
    const char *prog_name = argv[0];
    int is_legacy_name = (strstr(prog_name, "bnlangc") != NULL);

    /* Parse argv */
    for (int i = 1; i < argc; i++) {
        const char *arg = argv[i];
        if (strcmp(arg, "--no-color") == 0) {
            no_color = 1;
        } else if (strcmp(arg, "--keep") == 0) {
            keep_temp = 1;
        } else if (strcmp(arg, "--interp") == 0) {
            interp_mode = 1;
        } else if (strcmp(arg, "--verbose") == 0) {
            verbose = 1;
        } else if (strcmp(arg, "-o") == 0) {
            if (i + 1 >= argc) {
                fprintf(stderr, "kagu: -o requires a path argument\n");
                return 2;
            }
            out_path = argv[++i];
        } else if (strcmp(arg, "--input") == 0) {
            if (i + 1 >= argc) {
                fprintf(stderr, "kagu: --input requires an argument\n");
                return 2;
            }
            input_data = argv[++i];
        } else if (strcmp(arg, "--version") == 0) {
            if (!subcmd) subcmd = "version";
        } else if (strcmp(arg, "--help") == 0 || strcmp(arg, "-h") == 0) {
            if (!subcmd) subcmd = "help";
        } else if (arg[0] == '-') {
            /* Support legacy flags if invoked as bnlangc */
            if (is_legacy_name) {
                if (strcmp(arg, "--tokens") == 0) subcmd = "tokens";
                else if (strcmp(arg, "--ast") == 0) subcmd = "ast";
                else if (strcmp(arg, "--json") == 0) subcmd = "json";
                else if (strcmp(arg, "--check") == 0) subcmd = "check";
                else if (strcmp(arg, "--run") == 0) { subcmd = "run"; interp_mode = 1; }
                else {
                    fprintf(stderr, "kagu: unknown flag: %s\n", arg);
                    return 2;
                }
            } else {
                fprintf(stderr, "kagu: unknown flag: %s\n", arg);
                return 2;
            }
        } else {
            /* Non-flag argument */
            if (!subcmd) {
                if (is_known_subcommand(arg)) {
                    subcmd = arg;
                } else if (is_legacy_name && has_bnl_ext(arg)) {
                    subcmd = "c";
                    filename = arg;
                } else {
                    subcmd = arg; /* will be rejected by unknown subcommand check */
                }
            } else if (!filename) {
                filename = arg;
            } else {
                fprintf(stderr, "kagu: unexpected extra argument: %s\n", arg);
                return 2;
            }
        }
    }

    if (!subcmd) {
        print_general_help(stderr);
        return 2;
    }

    if (strcmp(subcmd, "help") == 0) {
        if (filename) {
            return print_subcommand_help(filename, stdout);
        }
        print_general_help(stdout);
        return 0;
    }

    if (strcmp(subcmd, "version") == 0) {
        printf("kagu 2.1.0\n");
        return 0;
    }

    if (strcmp(subcmd, "doctor") == 0) {
        const char *cc = cc_find();
        if (!cc) {
            report_err_no_compiler();
            return 3;
        }
        fprintf(stderr, "BNLang version: 2.1.0\n");
        fprintf(stderr, "C compiler    : %s\n", cc_name(cc));
        fprintf(stderr, "Command       : %s\n", cc);
        fprintf(stderr, "Temp directory: %s\n", cc_temp_dir());
        return 0;
    }

    if (strcmp(subcmd, "build") == 0) {
        if (!filename) {
            fprintf(stderr, "kagu: 'build' requires a .bnl input file\n");
            return 2;
        }
        if (!has_bnl_ext(filename)) {
            report_err_wrong_ext();
            return 2;
        }
        return run_build_executable(filename, out_path, keep_temp, verbose, no_color);
    }

    if (strcmp(subcmd, "run") == 0) {
        if (!filename) {
            fprintf(stderr, "kagu: 'run' requires a .bnl input file\n");
            return 2;
        }
        if (!has_bnl_ext(filename)) {
            report_err_wrong_ext();
            return 2;
        }

        /* If invoked in interpreter mode (--interp or legacy --run), provide interpreter */
        if (interp_mode) {
            char *buffer = read_source_file(filename);
            if (!buffer) return 2;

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

            int exit_code = 0;
            if (errors.count > 0) {
                if (is_legacy_name) {
                    fprintf(stderr, "--- errors (%d) ---\n", errors.count);
                    for (int i = 0; i < errors.count; i++) {
                        fprintf(stderr, "%s\n", errors.items[i].message);
                        if (errors.items[i].suggestion) {
                            fprintf(stderr, "%s\n", errors.items[i].suggestion);
                        }
                    }
                } else {
                    report_compile_errors(&errors, no_color);
                }
                exit_code = 1;
            } else {
                StrBuf out;
                sb_init(&out);
                char *stdin_allocated = NULL;
                const char *actual_input = input_data;
                if (!actual_input || actual_input[0] == '\0') {
                    if (!ISATTY(0) || ast_has_input(root)) {
                        stdin_allocated = read_all_stdin();
                        actual_input = stdin_allocated ? stdin_allocated : "";
                    }
                }

                if (root && root->type == N_PROGRAM) {
                    interp_run(root, &out, &errors, actual_input);
                }

                if (stdin_allocated) {
                    free(stdin_allocated);
                }

                if (errors.count > 0) {
                    if (is_legacy_name) {
                        fprintf(stderr, "--- errors (%d) ---\n", errors.count);
                        for (int i = 0; i < errors.count; i++) {
                            fprintf(stderr, "%s\n", errors.items[i].message);
                            if (errors.items[i].suggestion) {
                                fprintf(stderr, "%s\n", errors.items[i].suggestion);
                            }
                        }
                    } else {
                        report_compile_errors(&errors, no_color);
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
            free(buffer);
            return exit_code;
        }

        return run_program(filename, keep_temp, verbose, no_color);
    }

    if (!is_known_subcommand(subcmd)) {
        fprintf(stderr, "kagu: unknown subcommand '%s'\n\n", subcmd);
        print_subcommands_list(stderr);
        return 2;
    }

    /* Subcommands below require a file */
    if (!filename) {
        fprintf(stderr, "kagu: subcommand '%s' requires a .bnl input file\n", subcmd);
        return 2;
    }

    char *buffer = read_source_file(filename);
    if (!buffer) {
        return 2;
    }

    int exit_code = 0;

    if (strcmp(subcmd, "tokens") == 0) {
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
            } else if (t->type == T_CHAR_LIT) {
                printf("%-7s %-15s %-10s (%d)\n", pos, token_type_to_str(t->type), t->lexeme, t->literal.ch);
            } else {
                printf("%-7s %-15s %s\n", pos, token_type_to_str(t->type), t->lexeme);
            }
        }

        if (errors.count > 0) {
            report_compile_errors(&errors, no_color);
            exit_code = 1;
        }

        tokens_free(tokens, token_count);
        err_free(&errors);
    } else if (strcmp(subcmd, "ast") == 0) {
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
        if (tree_str) {
            printf("%s", tree_str);
            free(tree_str);
        }

        if (errors.count > 0) {
            report_compile_errors(&errors, no_color);
            exit_code = 1;
        }

        st_free();
        ast_arena_free_all();
        tokens_free(tokens, token_count);
        err_free(&errors);
    } else if (strcmp(subcmd, "json") == 0) {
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

        if (errors.count > 0) {
            exit_code = 1;
        }

        st_free();
        ast_arena_free_all();
        tokens_free(tokens, token_count);
        err_free(&errors);
    } else if (strcmp(subcmd, "check") == 0 || strcmp(subcmd, "c") == 0) {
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
            if (is_legacy_name) {
                fprintf(stderr, "--- errors (%d) ---\n", errors.count);
                for (int i = 0; i < errors.count; i++) {
                    fprintf(stderr, "%s\n", errors.items[i].message);
                    if (errors.items[i].suggestion) {
                        fprintf(stderr, "%s\n", errors.items[i].suggestion);
                    }
                }
            } else {
                report_compile_errors(&errors, no_color);
            }
            exit_code = 1;
        } else if (strcmp(subcmd, "c") == 0) {
            StrBuf out;
            sb_init(&out);
            if (root && root->type == N_PROGRAM) {
                codegen_program(&out, root);
            }
            char *c_code = sb_take(&out);
            if (c_code) {
                if (out_path) {
                    FILE *fout = fopen(out_path, "wb");
                    if (!fout) {
                        fprintf(stderr, "kagu: could not open output file '%s' for writing\n", out_path);
                        exit_code = 2;
                    } else {
                        fputs(c_code, fout);
                        fclose(fout);
                    }
                } else {
                    printf("%s", c_code);
                }
                free(c_code);
            }
            sb_free(&out);
        }

        st_free();
        ast_arena_free_all();
        tokens_free(tokens, token_count);
        err_free(&errors);
    }

    free(buffer);
    return exit_code;
}
