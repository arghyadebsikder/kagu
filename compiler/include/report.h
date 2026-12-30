#ifndef BNLANG_REPORT_H
#define BNLANG_REPORT_H

#include "error.h"

/* Returns 1 if color is enabled (terminal supports it and no_color is 0). */
int report_color_enabled(int no_color);

/* Print compilation errors in K5 format to stderr. */
void report_compile_errors(const ErrorList *errors, int no_color);

/* Print K1: no C compiler found message to stderr. */
void report_err_no_compiler(void);

/* Print K2: file not found message to stderr. */
void report_err_file_not_found(const char *filename);

/* Print K3: wrong file extension message to stderr. */
void report_err_wrong_ext(void);

/* Print K4: internal bug / generated C failed to compile message to stderr. */
void report_err_c_compile_failed(const char *c_file_path);

#endif /* BNLANG_REPORT_H */
