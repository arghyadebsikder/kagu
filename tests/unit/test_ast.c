#include <stdio.h>
#include <stdlib.h>
#include "ast.h"

void run_test() {
    printf("Building first tree...\n");
    Node *prog1 = node_new(N_PROGRAM, 1);
    prog1->as.program.items = NULL;
    prog1->as.program.count = 0;
    
    Node *var1 = node_new(N_VAR_DECL, 1);
    var1->as.var_decl.t = TYPE_INT;
    var1->as.var_decl.name = malloc(10);
    snprintf(var1->as.var_decl.name, 10, "x");
    var1->as.var_decl.init = node_new(N_LITERAL_NUM, 1);
    var1->as.var_decl.init->as.num.value = 5.0;

    int cap = 0;
    node_add_child(&prog1->as.program.items, &prog1->as.program.count, &cap, var1);
    
    char *dump1 = ast_to_string(prog1);
    printf("Dump 1:\n%s\n", dump1);
    free(dump1);
    
    printf("Freeing and resetting arena...\n");
    ast_arena_free_all();
    ast_arena_reset(); // just to ensure no stale pointers are left
    
    printf("Building second tree...\n");
    Node *prog2 = node_new(N_PROGRAM, 1);
    prog2->as.program.items = NULL;
    prog2->as.program.count = 0;
    
    Node *str_lit = node_new(N_LITERAL_STR, 1);
    str_lit->as.str.value = malloc(10);
    snprintf(str_lit->as.str.value, 10, "hello");
    
    cap = 0;
    node_add_child(&prog2->as.program.items, &prog2->as.program.count, &cap, str_lit);
    
    char *dump2 = ast_to_string(prog2);
    printf("Dump 2:\n%s\n", dump2);
    free(dump2);
    
    printf("Freeing final arena...\n");
    ast_arena_free_all();
}

int main() {
    run_test();
    return 0;
}
