#include <stdio.h>
#include <string.h>

int main(void) {
    int t[3] = {10, 20, 30};
    int *p = &t[1];
    printf("%d\n", *p);
    *p = 99;
    printf("%d %d %d\n", t[0], t[1], t[2]);
    return 0;
}
