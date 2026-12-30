#include <stdio.h>

int main(void) {
    float neg = 0;
    neg -= 2.5;
    float small = 0.05;
    float large = 1234.5;
    float tie = 2.675;
    printf("%.0f\n", neg);
    printf("%.2f\n", neg);
    printf("%.1f\n", small);
    printf("%.3f\n", small);
    printf("%.0f\n", large);
    printf("%.2f\n", large);
    printf("%.2f\n", tie);
    return 0;
}
