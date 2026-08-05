#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include <string.h>
#include "symtab.h"

int main() {
    st_init();

    // Push scope 1 (global)
    st_push_scope();
    assert(st_declare("x", 0, 1) == 1); // 0 is some DataType value, e.g. T_TYPE_INT if it exists
    
    Symbol *sym = st_lookup("x");
    assert(sym != NULL);
    assert(sym->declared_line == 1);
    
    // Push scope 2
    st_push_scope();
    assert(st_declare("x", 0, 2) == 1);
    
    sym = st_lookup("x");
    assert(sym != NULL);
    assert(sym->declared_line == 2);
    
    // Push scope 3
    st_push_scope();
    assert(st_declare("x", 0, 3) == 1);
    
    // Duplicate declaration in same scope should fail
    assert(st_declare("x", 0, 4) == 0);
    
    sym = st_lookup("x");
    assert(sym != NULL);
    assert(sym->declared_line == 3);
    
    // Pop scope 3
    st_pop_scope();
    sym = st_lookup("x");
    assert(sym != NULL);
    assert(sym->declared_line == 2); // Now sees scope 2
    
    // Pop scope 2
    st_pop_scope();
    sym = st_lookup("x");
    assert(sym != NULL);
    assert(sym->declared_line == 1); // Now sees scope 1
    
    // Pop scope 1
    st_pop_scope();
    sym = st_lookup("x");
    assert(sym == NULL); // No scopes left
    
    // Test for memory leaks on multiple pushes and pops
    for (int i = 0; i < 1000; i++) {
        st_push_scope();
        st_declare("temp", 0, i);
        st_pop_scope();
    }
    
    st_free();
    printf("All symtab tests passed.\n");
    return 0;
}
