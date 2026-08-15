#include <stdio.h>
#include <string.h>

int main(void) {
    int a = 1;
    int b = 2;
    int c = 3;
    if (a == 1 && b == 2 || c == 0) {
        printf("mixed 1\n");
    }
    if (a == 0 && b == 2 || c == 3) {
        printf("mixed 2\n");
    }
    if (!(a == 0) && !(c == 0)) {
        printf("mixed 3\n");
    }
    return 0;
}
