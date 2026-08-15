#include <stdio.h>
#include <string.h>

int nil() {
    return 42;
}

int main(void) {
    printf("%d", nil());
    return 0;
}
