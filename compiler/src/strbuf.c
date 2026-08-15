#include "strbuf.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <stdarg.h>

void sb_init(StrBuf *b) {
    b->data = NULL;
    b->len = 0;
    b->cap = 0;
}

static void sb_grow(StrBuf *b, size_t needed) {
    if (b->len + needed + 1 <= b->cap) return;
    
    size_t new_cap = b->cap == 0 ? 256 : b->cap;
    while (new_cap < b->len + needed + 1) {
        new_cap *= 2;
    }
    
    char *new_data = realloc(b->data, new_cap);
    if (!new_data) {
        fprintf(stderr, "Out of memory in StrBuf\n");
        exit(1);
    }
    
    b->data = new_data;
    b->cap = new_cap;
}

void sb_append(StrBuf *b, const char *s) {
    if (!s) return;
    size_t l = strlen(s);
    if (l == 0) return;
    
    sb_grow(b, l);
    memcpy(b->data + b->len, s, l);
    b->len += l;
    b->data[b->len] = '\0';
}

void sb_append_char(StrBuf *b, char c) {
    sb_grow(b, 1);
    b->data[b->len++] = c;
    b->data[b->len] = '\0';
}

void sb_appendf(StrBuf *b, const char *fmt, ...) {
    va_list args;
    va_start(args, fmt);
    int needed = vsnprintf(NULL, 0, fmt, args);
    va_end(args);

    if (needed < 0) return;

    sb_grow(b, (size_t)needed);
    
    va_start(args, fmt);
    vsnprintf(b->data + b->len, needed + 1, fmt, args);
    va_end(args);

    b->len += needed;
}

void sb_append_escaped(StrBuf *b, const char *s) {
    if (!s) return;
    for (const char *p = s; *p != '\0'; p++) {
        char c = *p;
        switch (c) {
            case '"':  sb_append(b, "\\\""); break;
            case '\\': sb_append(b, "\\\\"); break;
            case '\n': sb_append(b, "\\n"); break;
            case '\t': sb_append(b, "\\t"); break;
            case '\r': sb_append(b, "\\r"); break;
            default:
                if ((unsigned char)c < 0x20) {
                    sb_appendf(b, "\\u%04x", (unsigned char)c);
                } else {
                    sb_append_char(b, c);
                }
                break;
        }
    }
}

void sb_indent(StrBuf *b, int level) {
    for (int i = 0; i < level * 4; i++) {
        sb_append_char(b, ' ');
    }
}

char *sb_take(StrBuf *b) {
    char *out = b->data;
    if (!out) {
        // If nothing was appended, return an empty string
        out = malloc(1);
        if (out) out[0] = '\0';
    }
    sb_init(b);
    return out;
}

void sb_free(StrBuf *b) {
    if (b->data) {
        free(b->data);
    }
    sb_init(b);
}

char *dup_string(const char *s) {
    if (!s) return NULL;
    char *copy = malloc(strlen(s) + 1);
    if (copy) strcpy(copy, s);
    return copy;
}
