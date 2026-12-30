#include <stdio.h>

int nil() {
    return 42;
}

int main(void) {
    printf("%d", nil());
    return 0;
}
