#include <stdio.h>
#include <string.h>

int main(void) {
    int a = 1;
    int b = 2;
    if (a == 1 && b == 2) {
        printf("ebong kaj kore\n");
    }
    if (a == 0 || b == 2) {
        printf("tasara kaj kore\n");
    }
    if (!(a == 0)) {
        printf("ulto kaj kore\n");
    }
    return 0;
}
