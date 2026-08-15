#include <stdio.h>
#include <string.h>

int main(void) {
    int t[6] = {5, 2, 9, 1, 7, 3};
    for (int i = 0; i < 5; i++) {
        for (int j = 0; j < 5 - i; j++) {
            if (t[j] > t[j + 1]) {
                int tmp = t[j];
                t[j] = t[j + 1];
                t[j + 1] = tmp;
            }
        }
    }
    for (int i = 0; i < 6; i++) {
        printf("%d ", t[i]);
    }
    printf("\n");
    return 0;
}
