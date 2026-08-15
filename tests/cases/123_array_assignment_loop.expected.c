#include <stdio.h>
#include <string.h>

int main(void) {
    int t[3];
    t[0] = 100;
    t[1] = 200;
    t[2] = t[0] + t[1];
    printf("%d\n", t[2]);
    return 0;
}
