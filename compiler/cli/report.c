#include "report.h"
#include <stdio.h>
#include <string.h>

#ifdef _WIN32
#include <io.h>
#include <windows.h>
#ifndef ENABLE_VIRTUAL_TERMINAL_PROCESSING
#define ENABLE_VIRTUAL_TERMINAL_PROCESSING 0x0004
#endif
#else
#include <unistd.h>
#endif

int report_color_enabled(int no_color) {
    if (no_color) {
        return 0;
    }

#ifdef _WIN32
    if (!_isatty(1) || !_isatty(2)) {
        return 0;
    }
    HANDLE hOut = GetStdHandle(STD_ERROR_HANDLE);
    if (hOut == INVALID_HANDLE_VALUE || hOut == NULL) {
        return 0;
    }
    DWORD mode = 0;
    if (!GetConsoleMode(hOut, &mode)) {
        return 0;
    }
    if (!(mode & ENABLE_VIRTUAL_TERMINAL_PROCESSING)) {
        mode |= ENABLE_VIRTUAL_TERMINAL_PROCESSING;
        if (!SetConsoleMode(hOut, mode)) {
            return 0;
        }
    }
    return 1;
#else
    return isatty(1) && isatty(2);
#endif
}

static const char *extract_msg_body(const char *msg) {
    if (!msg) {
        return "";
    }
    if (strncmp(msg, "Line ", 5) == 0) {
        const char *colon = strchr(msg + 5, ':');
        if (colon && *(colon + 1) == ' ') {
            return colon + 2;
        }
    }
    return msg;
}

void report_compile_errors(const ErrorList *errors, int no_color) {
    if (!errors || errors->count == 0) {
        return;
    }

    int color = report_color_enabled(no_color);

    if (color) {
        fprintf(stderr, "\033[1;31m--- bhul (%d) ---\033[0m\n", errors->count);
    } else {
        fprintf(stderr, "--- bhul (%d) ---\n", errors->count);
    }

    for (int i = 0; i < errors->count; i++) {
        const CompileError *err = &errors->items[i];
        const char *body = extract_msg_body(err->message);
        char loc[32];
        int col = err->col <= 0 ? 1 : err->col;
        snprintf(loc, sizeof(loc), "Line %d:%d", err->line, col);

        if (color) {
            fprintf(stderr, "\033[1;36m%-11s\033[0m \033[1m%s\033[0m\n",
                    loc, body);
            if (err->suggestion && err->suggestion[0] != '\0') {
                fprintf(stderr, "           \033[0;33m%s\033[0m\n", err->suggestion);
            }
        } else {
            fprintf(stderr, "%-11s %s\n", loc, body);
            if (err->suggestion && err->suggestion[0] != '\0') {
                fprintf(stderr, "           %s\n", err->suggestion);
            }
        }
    }
}

void report_err_no_compiler(void) {
    fprintf(stderr,
            "kagu: C compiler paoa jay nai. gcc install koro.\n"
            "      (No C compiler found. Please install gcc.)\n"
            "      Ubuntu : sudo apt install build-essential\n"
            "      Windows: install MSYS2 or MinGW-w64\n"
            "      macOS  : xcode-select --install\n"
            "Ba C compiler chara cholate: kagu run --interp file.bnl\n");
}

void report_err_file_not_found(const char *filename) {
    fprintf(stderr, "kagu: \"%s\" khuje pawa jay nai. (File not found.)\n",
            filename ? filename : "");
}

void report_err_wrong_ext(void) {
    fprintf(stderr, "kagu: file ta \".bnl\" hote hobe. (Expected a .bnl file.)\n");
}

void report_err_c_compile_failed(const char *c_file_path) {
    fprintf(stderr,
            "kagu: bhitorer bug — banano C code compile hoy nai.\n"
            "      (Internal bug: the generated C did not compile.)\n"
            "      C file rakha holo: %s\n"
            "      Ei file ta niye issue report koro.\n",
            c_file_path ? c_file_path : "");
}

