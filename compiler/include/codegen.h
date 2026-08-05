#ifndef BNLANG_CODEGEN_H
#define BNLANG_CODEGEN_H

#include "ast.h"
#include "strbuf.h"

/*
 * Generates C code for an expression AST node and appends it to `out`.
 */
void codegen_expression(StrBuf *out, Node *expr);

/*
 * Generates C code for a statement AST node and appends it to `out`,
 * properly indenting by `depth * 4` spaces.
 */
void codegen_statement(StrBuf *out, Node *stmt, int depth);

/*
 * Generates C code for the entire program, including headers, 
 * user functions, and wrapping top-level statements in main().
 */
void codegen_program(StrBuf *out, Node *program);

#endif /* BNLANG_CODEGEN_H */
