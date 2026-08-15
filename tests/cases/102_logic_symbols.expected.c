#include <stdio.h>
#include <string.h>

int main(void) {
    int a = 1;
    int b = 0;
    if (a == 1 && b == 0) {
        printf("dui tai thik\n");
    }
    if (a == 5 || b == 0) {
        printf("ekta thik\n");
    }
    if (!(a == b)) {
        printf("alada\n");
    }
    return 0;
}
