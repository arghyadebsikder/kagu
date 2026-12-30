#include <stdio.h>

int main(void) {
    float m1 = 0;
    float m2 = 0;
    float m3 = 0;
    printf("Tin ti mark dao: \n");
    fflush(stdout);
    scanf("%f", &m1);
    scanf("%f", &m2);
    scanf("%f", &m3);
    float mot = m1 + m2 + m3;
    float gor = mot / 3;
    printf("Mot: %.1f\n", mot);
    printf("Gor: %.2f\n", gor);
    return 0;
}
