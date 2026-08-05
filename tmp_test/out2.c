#include <stdio.h>
#include <string.h>

int jog(int a, int b) {
    return a + b;
}

int nil() {
    return 0;
}

int main(void) {
    int r = jog(2, 3) + nil();
    char n[100] = "hello";
    printf("%d", r);
    return 0;
}
