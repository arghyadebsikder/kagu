#include "error.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <stdarg.h>

#define MAX_ERRORS 50

void err_init(ErrorList *e) {
    e->count = 0;
    e->cap = 8;
    e->items = malloc(e->cap * sizeof(CompileError));
}

static char *duplicate_string(const char *s) {
    if (!s) return NULL;
    size_t len = strlen(s);
    char *copy = malloc(len + 1);
    if (copy) {
        memcpy(copy, s, len + 1);
    }
    return copy;
}

void err_add_hint(ErrorList *e, ErrorKind k, int line, int col, const char *msg, const char *suggestion) {
    if (e->count >= MAX_ERRORS) {
        return; /* silently ignore */
    }

    if (e->count >= e->cap) {
        e->cap *= 2;
        e->items = realloc(e->items, e->cap * sizeof(CompileError));
    }

    CompileError *err = &e->items[e->count++];
    err->kind = k;
    err->line = line;
    err->col = col;
    err->message = duplicate_string(msg);
    err->suggestion = duplicate_string(suggestion);
}

void err_add(ErrorList *e, ErrorKind k, int line, int col, const char *msg) {
    err_add_hint(e, k, line, col, msg, NULL);
}

void err_addf(ErrorList *e, ErrorKind k, int line, int col, const char *fmt, ...) {
    if (e->count >= MAX_ERRORS) {
        return;
    }

    va_list args1, args2;
    va_start(args1, fmt);
    va_copy(args2, args1);

    int len = vsnprintf(NULL, 0, fmt, args1);
    va_end(args1);

    if (len < 0) {
        va_end(args2);
        return;
    }

    char *buf = malloc(len + 1);
    if (buf) {
        vsnprintf(buf, len + 1, fmt, args2);
    }
    va_end(args2);

    if (e->count >= e->cap) {
        e->cap *= 2;
        e->items = realloc(e->items, e->cap * sizeof(CompileError));
    }

    CompileError *err = &e->items[e->count++];
    err->kind = k;
    err->line = line;
    err->col = col;
    err->message = buf;
    err->suggestion = NULL;
}

static int compare_errors(const void *a, const void *b) {
    const CompileError *ea = (const CompileError *)a;
    const CompileError *eb = (const CompileError *)b;

    if (ea->line != eb->line) {
        return ea->line - eb->line;
    }
    return ea->col - eb->col;
}

void err_sort(ErrorList *e) {
    if (e->count > 1) {
        qsort(e->items, e->count, sizeof(CompileError), compare_errors);
    }
}

void err_free(ErrorList *e) {
    if (!e->items) return;
    for (int i = 0; i < e->count; i++) {
        free(e->items[i].message);
        free(e->items[i].suggestion);
    }
    free(e->items);
    e->items = NULL;
    e->count = 0;
    e->cap = 0;
}
