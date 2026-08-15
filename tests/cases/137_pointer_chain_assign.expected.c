#include <stdio.h>
#include <string.h>

int main(void) {
    int a = 10;
    int b = 20;
    int *p = &a;
    *p = 11;
    p = &b;
    *p = 22;
    printf("%d %d\n", a, b);
    return 0;
}
