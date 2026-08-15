#include <stdio.h>
#include <string.h>

int main(void) {
    int t[5];
    float d[2] = {1.5, 2.5};
    for (int i = 0; i < 5; i++) {
        scanf("%d", &t[i]);
    }
    for (int i = 0; i < 5; i++) {
        printf("%d ", t[i]);
    }
    printf("\n%.2f\n", d[0]);
    return 0;
}
