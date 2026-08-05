
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
extern char *bnlang_compile(const char *);
extern void  bnlang_free(char *);
int main(void) {
    const char *src = "shongkha x = 5;\ndekhao(x);\n";
    char *first = bnlang_compile(src);
    char *copy = strdup(first);
    bnlang_free(first);
    for (int i = 0; i < 500; i++) {
        char *r = bnlang_compile(src);
        if (strcmp(r, copy) != 0) { 
            printf("DIVERGED at %d\n", i); 
            printf("EXPECTED:\n%s\n", copy);
            printf("GOT:\n%s\n", r);
            return 1; 
        }
        bnlang_free(r);
    }
    printf("500 identical\n");
    free(copy);
    return 0;
}

