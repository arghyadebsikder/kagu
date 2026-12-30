#include <stdio.h>

float gor(float a, float b) {
    return (a + b) / 2;
}

int main(void) {
    float talika[3];
    talika[0] = 1.25;
    talika[1] = 6.75;
    talika[2] = 9.5;
    float x = 7.5;
    float *p = &x;
    printf("%.1f\n", talika[0]);
    printf("%.3f\n", talika[1]);
    printf("%.2f\n", *p);
    printf("%.1f\n", gor(3.5, 4.5));
    return 0;
}
