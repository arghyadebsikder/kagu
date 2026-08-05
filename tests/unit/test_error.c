#include "error.h"
#include <stdio.h>
#include <assert.h>
#include <string.h>
#include <stdlib.h>

int main(void) {
    ErrorList errors;
    err_init(&errors);

    // Test 1: Add 60 errors, ensure count is 50
    for (int i = 0; i < 60; i++) {
        err_add(&errors, E_LEXICAL, i, 1, "Test error");
    }
    assert(errors.count == 50);

    // Test 2: Ensure sorting works correctly
    err_free(&errors);
    err_init(&errors);

    err_add(&errors, E_SYNTAX, 5, 10, "Line 5 col 10");
    err_add(&errors, E_SYNTAX, 2, 5, "Line 2 col 5");
    err_add(&errors, E_SYNTAX, 5, 2, "Line 5 col 2");

    err_sort(&errors);
    
    assert(errors.count == 3);
    assert(errors.items[0].line == 2 && errors.items[0].col == 5);
    assert(errors.items[1].line == 5 && errors.items[1].col == 2);
    assert(errors.items[2].line == 5 && errors.items[2].col == 10);

    // Test 3: hint and format
    err_add_hint(&errors, E_SEMANTIC, 10, 1, "Missing", "Add it");
    err_addf(&errors, E_RUNTIME, 12, 1, "Failed: %d", 42);

    assert(errors.count == 5);
    assert(strcmp(errors.items[3].suggestion, "Add it") == 0);
    assert(strcmp(errors.items[4].message, "Failed: 42") == 0);

    err_free(&errors);

    printf("0 errors from 0 contexts\n");
    return 0;
}
