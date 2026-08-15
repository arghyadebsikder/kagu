#include <stdio.h>
#include <string.h>

int main(void) {
    float f = 3.5;
    float *p = &f;
    printf("%.2f\n", *p);
    *p = 7.25;
    printf("%.2f %.2f\n", f, *p);
    return 0;
}
