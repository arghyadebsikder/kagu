#include <stdio.h>
#include <string.h>

int fill(int *p, int val) {
    *p = val;
    return 0;
}

int main(void) {
    int a = 0;
    fill(&a, 42);
    printf("%d\n", a);
    return 0;
}
