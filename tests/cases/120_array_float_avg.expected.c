#include <stdio.h>
#include <string.h>

int main(void) {
    float t[4] = {1.5, 2.5, 3.5, 4.5};
    float sum = 0;
    for (int i = 0; i < 4; i++) {
        sum += t[i];
    }
    float avg = sum / 4;
    printf("%.2f\n", avg);
    return 0;
}
