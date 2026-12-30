#include <stdio.h>

int a() {
    return 1;
}

int b() {
    return 2;
}

int main(void) {
    printf("%d", a() + b());
    return 0;
}
