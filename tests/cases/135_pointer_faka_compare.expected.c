#include <stdio.h>
#include <string.h>
#include <stdlib.h>

int main(void) {
    int x = 100;
    int *p = NULL;
    if (p == NULL) {
        printf("p is faka\n");
    }
    p = &x;
    if (p != NULL) {
        printf("p is not faka: %d\n", *p);
    }
    return 0;
}
