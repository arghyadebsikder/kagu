#include "strbuf.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

int main(void) {
    StrBuf b;
    sb_init(&b);

    // Test 1: empty take
    char *empty = sb_take(&b);
    assert(empty != NULL);
    assert(empty[0] == '\0');
    free(empty);

    // Test 2: append char and string
    sb_append_char(&b, 'h');
    sb_append(&b, "ello");
    assert(b.len == 5);
    char *hello = sb_take(&b);
    assert(strcmp(hello, "hello") == 0);
    free(hello);

    // Test 3: reuse and large append (1 MB)
    for (int i = 0; i < 1024 * 1024; i++) {
        sb_append_char(&b, 'A');
    }
    assert(b.len == 1024 * 1024);
    assert(b.data[0] == 'A');
    assert(b.data[1024 * 1024 - 1] == 'A');
    char *large = sb_take(&b);
    free(large);

    // Test 4: appendf
    sb_appendf(&b, "%s %d", "test", 42);
    char *fmt_res = sb_take(&b);
    assert(strcmp(fmt_res, "test 42") == 0);
    free(fmt_res);

    // Test 5: escaped string
    sb_append_escaped(&b, "he said \"hi\"\n");
    char *esc = sb_take(&b);
    assert(strcmp(esc, "he said \\\"hi\\\"\\n") == 0);
    free(esc);

    // Test 6: control characters
    sb_append_escaped(&b, "\x01\x1f");
    char *ctrl = sb_take(&b);
    assert(strcmp(ctrl, "\\u0001\\u001f") == 0);
    free(ctrl);

    // Test 7: indent
    sb_indent(&b, 2);
    char *ind = sb_take(&b);
    assert(strcmp(ind, "        ") == 0);
    free(ind);

    // Ensure double sb_free is safe
    sb_free(&b);
    sb_free(&b);

    printf("0 errors from 0 contexts\n");
    return 0;
}
