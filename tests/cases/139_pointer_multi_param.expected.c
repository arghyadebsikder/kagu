#include <stdio.h>
#include <string.h>

int hishab(int a, int b, int *jog, int *biyog) {
    *jog = a + b;
    *biyog = a - b;
    return 0;
}

int main(void) {
    int sum = 0;
    int diff = 0;
    hishab(30, 12, &sum, &diff);
    printf("Sum: %d, Diff: %d\n", sum, diff);
    return 0;
}
