#include <stdio.h>
#include <string.h>

int boro_choto(int a, int b, int *boro, int *choto) {
    if (a > b) {
        *boro = a;
        *choto = b;
    } else {
        *boro = b;
        *choto = a;
    }
    return 0;
}

int main(void) {
    int max = 0;
    int min = 0;
    boro_choto(15, 42, &max, &min);
    printf("Boro: %d, Choto: %d\n", max, min);
    return 0;
}
