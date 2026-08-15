#ifndef STRBUF_H
#define STRBUF_H

#include <stddef.h>

typedef struct {
    char *data;
    size_t len;
    size_t cap;
} StrBuf;

void  sb_init(StrBuf *b);
void  sb_append(StrBuf *b, const char *s);
void  sb_append_char(StrBuf *b, char c);
void  sb_appendf(StrBuf *b, const char *fmt, ...);
void  sb_append_escaped(StrBuf *b, const char *s);
void  sb_indent(StrBuf *b, int level);
char *sb_take(StrBuf *b);
void  sb_free(StrBuf *b);
char *dup_string(const char *s);   /* malloc + copy; NULL-safe */

#endif // STRBUF_H
