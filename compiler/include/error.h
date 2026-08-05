#ifndef BNLANG_ERROR_H
#define BNLANG_ERROR_H

typedef enum {
    E_LEXICAL,
    E_SYNTAX,
    E_SEMANTIC,
    E_RUNTIME
} ErrorKind;

typedef struct {
    ErrorKind kind;
    int line;
    int col;
    char *message;      /* Bangalish, owned */
    char *suggestion;   /* optional, may be NULL, owned */
} CompileError;

typedef struct {
    CompileError *items;
    int count;
    int cap;
} ErrorList;

void err_init(ErrorList *e);
void err_add(ErrorList *e, ErrorKind k, int line, int col, const char *msg);
void err_add_hint(ErrorList *e, ErrorKind k, int line, int col, const char *msg, const char *suggestion);
void err_addf(ErrorList *e, ErrorKind k, int line, int col, const char *fmt, ...);
void err_sort(ErrorList *e);           /* by line, then col */
void err_free(ErrorList *e);

#endif /* BNLANG_ERROR_H */
