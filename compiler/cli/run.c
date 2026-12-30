#if !defined(_WIN32) && !defined(__APPLE__)
#define _POSIX_C_SOURCE 200809L
#endif

#include "run.h"
#include "cc_detect.h"
#include "report.h"
#include "lexer.h"
#include "parser.h"
#include "ast.h"
#include "error.h"
#include "semantic.h"
#include "symtab.h"
#include "codegen.h"
#include "strbuf.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <direct.h>
#include <io.h>
#include <process.h>
#define PATH_SEP '\\'
#else
#include <unistd.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#define PATH_SEP '/'
#endif

static int s_temp_counter = 1;

static int has_bnl_extension(const char *path) {
    if (!path) return 0;
    size_t len = strlen(path);
    if (len < 4) return 0;
    return (strcmp(path + len - 4, ".bnl") == 0);
}

static char *read_file_contents(const char *filename) {
    if (!has_bnl_extension(filename)) {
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

    char *buffer = malloc((size_t)length + 1);
    if (!buffer) {
        fprintf(stderr, "kagu: memory allocation failed\n");
        fclose(f);
        return NULL;
    }

    size_t read_bytes = fread(buffer, 1, (size_t)length, f);
    buffer[read_bytes] = '\0';
    fclose(f);
    return buffer;
}

static int make_temp_dir(char *out_path, size_t out_sz) {
    const char *tmp_root = cc_temp_dir();
#ifdef _WIN32
    int pid = (int)_getpid();
    int counter = s_temp_counter++;
    snprintf(out_path, out_sz, "%s\\kagu-%d-%d", tmp_root, pid, counter);
    if (_mkdir(out_path) == 0) {
        return 0;
    }
    /* If directory exists, fall back to template with _mktemp_s */
    snprintf(out_path, out_sz, "%s\\kagu-%d-%d-XXXXXX", tmp_root, pid, counter);
    if (_mktemp_s(out_path, out_sz) == 0 && _mkdir(out_path) == 0) {
        return 0;
    }
    return -1;
#else
    int pid = (int)getpid();
    int counter = s_temp_counter++;
    snprintf(out_path, out_sz, "%s/kagu-%d-%d", tmp_root, pid, counter);
    if (mkdir(out_path, 0700) == 0) {
        return 0;
    }
    /* Fall back to mkdtemp */
    snprintf(out_path, out_sz, "%s/kagu-%d-%d-XXXXXX", tmp_root, pid, counter);
    if (mkdtemp(out_path) != NULL) {
        return 0;
    }
    return -1;
#endif
}

static void remove_temp_directory(const char *temp_dir, const char *prog_c_path, const char *prog_exe_path) {
    if (prog_c_path) {
        remove(prog_c_path);
    }
    if (prog_exe_path) {
        remove(prog_exe_path);
    }
    if (temp_dir) {
#ifdef _WIN32
        _rmdir(temp_dir);
#else
        rmdir(temp_dir);
#endif
    }
}

int run_build_executable(const char *bnl_filename, const char *out_path,
                         int keep_temp, int verbose, int no_color) {
    if (!bnl_filename) {
        fprintf(stderr, "kagu: 'build' requires a .bnl input file\n");
        return 2;
    }

    char *source = read_file_contents(bnl_filename);
    if (!source) {
        return 2;
    }

    /* Compile BNLang to C in-memory */
    ErrorList errors;
    err_init(&errors);
    int token_count = 0;
    Token *tokens = lexer_scan(source, &token_count, &errors);

    ast_arena_reset();
    Parser parser;
    parser_init(&parser, tokens, token_count, &errors);
    Node *root = parse_program(&parser);

    st_init();
    if (root) {
        semantic_analyze(root, &errors);
    }

    if (errors.count > 0) {
        report_compile_errors(&errors, no_color);
        st_free();
        ast_arena_free_all();
        tokens_free(tokens, token_count);
        err_free(&errors);
        free(source);
        return 1;
    }

    StrBuf c_code_buf;
    sb_init(&c_code_buf);
    if (root && root->type == N_PROGRAM) {
        codegen_program(&c_code_buf, root);
    }
    char *c_code = sb_take(&c_code_buf);
    sb_free(&c_code_buf);

    st_free();
    ast_arena_free_all();
    tokens_free(tokens, token_count);
    err_free(&errors);
    free(source);

    if (!c_code) {
        fprintf(stderr, "kagu: codegen failed to produce C output\n");
        return 4;
    }

    /* Check for host C compiler */
    const char *cc = cc_find();
    if (!cc) {
        free(c_code);
        report_err_no_compiler();
        return 3;
    }

    /* Create temporary directory */
    char temp_dir[1024];
    if (make_temp_dir(temp_dir, sizeof(temp_dir)) != 0) {
        fprintf(stderr, "kagu: could not create temporary directory\n");
        free(c_code);
        return 2;
    }

    /* Write C code to <temp_dir>/prog.c */
    char prog_c_path[1056];
    snprintf(prog_c_path, sizeof(prog_c_path), "%s%cprog.c", temp_dir, PATH_SEP);

    FILE *fc = fopen(prog_c_path, "wb");
    if (!fc) {
        fprintf(stderr, "kagu: could not write intermediate file '%s'\n", prog_c_path);
        remove_temp_directory(temp_dir, NULL, NULL);
        free(c_code);
        return 2;
    }
    fputs(c_code, fc);
    fclose(fc);
    free(c_code);

    /* Determine final executable output path */
    char resolved_out[1024];
    if (out_path && out_path[0] != '\0') {
        snprintf(resolved_out, sizeof(resolved_out), "%s", out_path);
    } else {
        size_t len = strlen(bnl_filename);
        size_t base_len = (len >= 4 && strcmp(bnl_filename + len - 4, ".bnl") == 0) ? len - 4 : len;
#ifdef _WIN32
        snprintf(resolved_out, sizeof(resolved_out), "%.*s.exe", (int)base_len, bnl_filename);
#else
        snprintf(resolved_out, sizeof(resolved_out), "%.*s", (int)base_len, bnl_filename);
#endif
    }

    /* Build command line:
     * <cc> -std=c11 -O1 -w -o "<out>" "<tmp>/prog.c" -lm
     */
    char cmd[4096];
#ifdef _WIN32
    /* On Windows, system() uses cmd.exe /c. If quotes are present, wrap the entire command in outer quotes. */
    if (verbose) {
        snprintf(cmd, sizeof(cmd), "\"\"%s\" -std=c11 -O2 -w -o \"%s\" \"%s\" -lm\"",
                 cc, resolved_out, prog_c_path);
    } else {
        snprintf(cmd, sizeof(cmd), "\"\"%s\" -std=c11 -O2 -w -o \"%s\" \"%s\" -lm > NUL 2>&1\"",
                 cc, resolved_out, prog_c_path);
    }
#else
    if (verbose) {
        snprintf(cmd, sizeof(cmd), "\"%s\" -std=c11 -O2 -w -o \"%s\" \"%s\" -lm",
                 cc, resolved_out, prog_c_path);
    } else {
        snprintf(cmd, sizeof(cmd), "\"%s\" -std=c11 -O2 -w -o \"%s\" \"%s\" -lm > /dev/null 2>&1",
                 cc, resolved_out, prog_c_path);
    }
#endif

    if (verbose) {
        /* Print exact command before executing */
        fprintf(stderr, "%s -std=c11 -O2 -w -o \"%s\" \"%s\" -lm\n",
                cc, resolved_out, prog_c_path);
    }

    int status = system(cmd);
    int compile_ok = 0;
#ifdef _WIN32
    compile_ok = (status == 0);
#else
    compile_ok = (status != -1 && WIFEXITED(status) && WEXITSTATUS(status) == 0);
#endif

    if (!compile_ok) {
        /* Internal bug: compiler failed on generated C */
        report_err_c_compile_failed(prog_c_path);
        /* Keep temp directory and prog.c on K4 error */
        return 4;
    }

    /* Cleanup temp directory */
    if (keep_temp) {
        /* --keep prints the temp directory path */
        fprintf(stderr, "%s\n", temp_dir);
    } else {
        remove_temp_directory(temp_dir, prog_c_path, NULL);
    }

    return 0;
}

int run_program(const char *bnl_filename, int keep_temp, int verbose, int no_color) {
    if (!bnl_filename) {
        fprintf(stderr, "kagu: 'run' requires a .bnl input file\n");
        return 2;
    }

    char *source = read_file_contents(bnl_filename);
    if (!source) {
        return 2;
    }

    /* 1. Compile BNLang to C in-memory */
    ErrorList errors;
    err_init(&errors);
    int token_count = 0;
    Token *tokens = lexer_scan(source, &token_count, &errors);

    ast_arena_reset();
    Parser parser;
    parser_init(&parser, tokens, token_count, &errors);
    Node *root = parse_program(&parser);

    st_init();
    if (root) {
        semantic_analyze(root, &errors);
    }

    if (errors.count > 0) {
        report_compile_errors(&errors, no_color);
        st_free();
        ast_arena_free_all();
        tokens_free(tokens, token_count);
        err_free(&errors);
        free(source);
        /* Never call the C compiler on a program with errors */
        return 1;
    }

    StrBuf c_code_buf;
    sb_init(&c_code_buf);
    if (root && root->type == N_PROGRAM) {
        codegen_program(&c_code_buf, root);
    }
    char *c_code = sb_take(&c_code_buf);
    sb_free(&c_code_buf);

    st_free();
    ast_arena_free_all();
    tokens_free(tokens, token_count);
    err_free(&errors);
    free(source);

    if (!c_code) {
        fprintf(stderr, "kagu: codegen failed to produce C output\n");
        return 4;
    }

    /* Check for host C compiler */
    const char *cc = cc_find();
    if (!cc) {
        free(c_code);
        report_err_no_compiler();
        return 3;
    }

    /* 2. Build temporary executable */
    char temp_dir[1024];
    if (make_temp_dir(temp_dir, sizeof(temp_dir)) != 0) {
        fprintf(stderr, "kagu: could not create temporary directory\n");
        free(c_code);
        return 2;
    }

    char prog_c_path[1056];
    snprintf(prog_c_path, sizeof(prog_c_path), "%s%cprog.c", temp_dir, PATH_SEP);

    FILE *fc = fopen(prog_c_path, "wb");
    if (!fc) {
        fprintf(stderr, "kagu: could not write intermediate file '%s'\n", prog_c_path);
        remove_temp_directory(temp_dir, NULL, NULL);
        free(c_code);
        return 2;
    }
    fputs(c_code, fc);
    fclose(fc);
    free(c_code);

    char prog_exe_path[1056];
#ifdef _WIN32
    snprintf(prog_exe_path, sizeof(prog_exe_path), "%s%cprog.exe", temp_dir, PATH_SEP);
#else
    snprintf(prog_exe_path, sizeof(prog_exe_path), "%s%cprog", temp_dir, PATH_SEP);
#endif

    char compile_cmd[4096];
#ifdef _WIN32
    /* On Windows, system() uses cmd.exe /c. Wrap entire command in outer quotes. */
    if (verbose) {
        snprintf(compile_cmd, sizeof(compile_cmd), "\"\"%s\" -std=c11 -O2 -w -o \"%s\" \"%s\" -lm\"",
                 cc, prog_exe_path, prog_c_path);
    } else {
        snprintf(compile_cmd, sizeof(compile_cmd), "\"\"%s\" -std=c11 -O2 -w -o \"%s\" \"%s\" -lm > NUL 2>&1\"",
                 cc, prog_exe_path, prog_c_path);
    }
#else
    if (verbose) {
        snprintf(compile_cmd, sizeof(compile_cmd), "\"%s\" -std=c11 -O2 -w -o \"%s\" \"%s\" -lm",
                 cc, prog_exe_path, prog_c_path);
    } else {
        snprintf(compile_cmd, sizeof(compile_cmd), "\"%s\" -std=c11 -O2 -w -o \"%s\" \"%s\" -lm > /dev/null 2>&1",
                 cc, prog_exe_path, prog_c_path);
    }
#endif

    if (verbose) {
        fprintf(stderr, "%s -std=c11 -O2 -w -o \"%s\" \"%s\" -lm\n",
                cc, prog_exe_path, prog_c_path);
    }

    int c_status = system(compile_cmd);
    int compile_ok = 0;
#ifdef _WIN32
    compile_ok = (c_status == 0);
#else
    compile_ok = (c_status != -1 && WIFEXITED(c_status) && WEXITSTATUS(c_status) == 0);
#endif

    if (!compile_ok) {
        report_err_c_compile_failed(prog_c_path);
        return 4;
    }

    /* 3. Execute with system() so it inherits stdin, stdout and stderr.
     * On Windows, cmd.exe /c strips leading and trailing quotes if quotes are present.
     * We wrap the command in an extra pair of quotes so that quoted paths remain quoted.
     */
    char run_cmd[2048];
#ifdef _WIN32
    snprintf(run_cmd, sizeof(run_cmd), "\"\"%s\"\"", prog_exe_path);
#else
    snprintf(run_cmd, sizeof(run_cmd), "\"%s\"", prog_exe_path);
#endif

    int run_status = system(run_cmd);
    int prog_exit = 0;
#ifdef _WIN32
    prog_exit = run_status;
#else
    if (WIFEXITED(run_status)) {
        prog_exit = WEXITSTATUS(run_status);
    } else if (WIFSIGNALED(run_status)) {
        prog_exit = 128 + WTERMSIG(run_status);
    } else {
        prog_exit = run_status;
    }
#endif

    /* 4. Delete temp directory unless --keep */
    if (keep_temp) {
        fprintf(stderr, "%s\n", temp_dir);
    } else {
        remove_temp_directory(temp_dir, prog_c_path, prog_exe_path);
    }

    /* 5. Return the program's exit status */
    return prog_exit;
}
