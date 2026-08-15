#include <stdio.h>
#include <string.h>

int main(void) {
    int x = 10;
    int *p = &x;
    printf("%d\n", *p);
    *p = 25;
    printf("%d %d\n", x, *p);
    return 0;
}
