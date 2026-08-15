#include <stdio.h>
#include <string.h>

int main(void) {
    int a = 7;
    a /= 2;
    printf("%d\n", a);
    int b = 0;
    b -= 7;
    b /= 2;
    printf("%d\n", b);
    float f = 1.5;
    f++;
    printf("%.2f\n", f);
    return 0;
}
