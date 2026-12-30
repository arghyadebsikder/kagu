#ifndef BNLANG_RUN_H
#define BNLANG_RUN_H

/* Compile a BNLang source file to native executable binary using the host C compiler.
 * Returns:
 *   0 on success
 *   1 on BNLang compile errors
 *   2 on I/O or argument errors
 *   3 on missing C compiler
 *   4 on internal C compiler rejection (message K4)
 */
int run_build_executable(const char *bnl_filename, const char *out_path,
                         int keep_temp, int verbose, int no_color);

/* Run a BNLang source file by compiling to a temporary executable and executing it.
 * Returns:
 *   program's exit code on execution
 *   1 on BNLang compile errors
 *   2 on I/O or argument errors
 *   3 on missing C compiler
 *   4 on internal C compiler rejection (message K4)
 */
int run_program(const char *bnl_filename, int keep_temp, int verbose, int no_color);

#endif /* BNLANG_RUN_H */
