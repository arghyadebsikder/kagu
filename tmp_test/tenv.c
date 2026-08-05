#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include <string.h>
#include "../compiler/include/interp.h"

int main(void) {
    Env *global = env_new(NULL);
    Value v1; v1.type = TYPE_INT; v1.as.i = 10;
    env_define(global, "x", v1);

    Value v2; v2.type = TYPE_STR; v2.as.s = "hello";
    env_define(global, "y", v2); 

    Env *local1 = env_new(global);
    Value v3; v3.type = TYPE_STR; v3.as.s = "world";
    env_define(local1, "x", v3); 

    Value out;
    int found = env_get(local1, "x", &out);
    assert(found && out.type == TYPE_STR && strcmp(out.as.s, "world") == 0);

    found = env_get(local1, "y", &out);
    assert(found && out.type == TYPE_STR && strcmp(out.as.s, "hello") == 0);

    Value v4; v4.type = TYPE_STR; v4.as.s = "updated";
    env_set(local1, "y", v4);

    found = env_get(global, "y", &out);
    assert(found && out.type == TYPE_STR && strcmp(out.as.s, "updated") == 0);

    // Test a second nested scope
    Env *local2 = env_new(local1);
    Value v5; v5.type = TYPE_FLOAT; v5.as.f = 3.14;
    env_define(local2, "z", v5);

    found = env_get(local2, "z", &out);
    assert(found && out.type == TYPE_FLOAT && out.as.f == 3.14);
    
    // Check shadowing
    found = env_get(local2, "x", &out);
    assert(found && out.type == TYPE_STR && strcmp(out.as.s, "world") == 0);

    // Test memory ownership over loops (simulating stress test)
    for (int i = 0; i < 1000; i++) {
        Env *tmp = env_new(local2);
        Value vt; vt.type = TYPE_STR; vt.as.s = "temporary_string";
        env_define(tmp, "loop_var", vt);
        
        Value vt2; vt2.type = TYPE_STR; vt2.as.s = "updated_temporary_string";
        env_set(tmp, "loop_var", vt2);
        
        env_free(tmp);
    }

    env_free(local2);
    env_free(local1);
    env_free(global);

    printf("Pass\n");
    return 0;
}
