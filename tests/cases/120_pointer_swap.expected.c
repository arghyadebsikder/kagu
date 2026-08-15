#include <stdio.h>
#include <string.h>

int bodlao(int *a, int *b) {
    int tmp = *a;
    *a = *b;
    *b = tmp;
    return 0;
}

int main(void) {
    int x = 1;
    int y = 2;
    bodlao(&x, &y);
    printf("%d %d\n", x, y);
    return 0;
}
