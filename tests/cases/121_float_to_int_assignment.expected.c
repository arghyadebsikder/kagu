#include <stdio.h>
#include <string.h>

int main(void) {
    float x = 3;
    float y = 3;
    int z = x * y / 2;
    printf("%d\n", z);
    z = 7.99;
    printf("%d\n", z);
    float f = 1.5;
    z *= f;
    printf("%d\n", z);
    return 0;
}
