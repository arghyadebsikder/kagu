#include <stdio.h>
#include <string.h>

int main(void) {
    float t[3] = {1.5, 2.5, 3.5};
    float *p = &t[0];
    *p = 10.5;
    p = &t[2];
    *p = 30.5;
    printf("%.2f %.2f %.2f\n", t[0], t[1], t[2]);
    return 0;
}
