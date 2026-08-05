#ifndef BNLANG_INTERP_H
#define BNLANG_INTERP_H

#include "ast.h"
#include "error.h"
#include "strbuf.h"

typedef struct {
    DataType type;
    union {
        int i;
        double f;
        char *s;
    } as;
} Value;

typedef struct Env Env;

typedef struct {
    StrBuf    *out;
    ErrorList *errors;
    int        halted;       /* fatal error or runtime guard tripped        */
    int        loop_count;   /* total iterations across all loops           */
    int        call_depth;   /* current function call nesting depth         */

    /* T-062: nao() input stream ------------------------------------------ */
    const char *stdin_data;  /* whitespace-separated token stream, may be NULL */
    int         stdin_pos;   /* byte offset into stdin_data for next read   */

    /* T-062: ferot (return) signal --------------------------------------- */
    int   returning;         /* 1 while unwinding back to the call site     */
    Value return_val;        /* value carried by the most recent ferot      */

    /* T-062: thamo (break) signal ---------------------------------------- */
    int   breaking;          /* 1 while unwinding back to the enclosing loop */
} InterpState;

Env  *env_new(Env *parent);
void  env_define(Env *e, const char *name, Value v);
int   env_get(Env *e, const char *name, Value *out);
int   env_set(Env *e, const char *name, Value v);
void  env_free(Env *e);

/* stdin_data: whitespace-separated input consumed by nao(); pass NULL for none */
void interp_run(Node *program, StrBuf *out, ErrorList *errors,
                const char *stdin_data);

void interp_reset(void);

#endif /* BNLANG_INTERP_H */
