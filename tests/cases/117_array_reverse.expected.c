#include <stdio.h>
#include <string.h>

int main(void) {
    int t[5] = {1, 2, 3, 4, 5};
    for (int i = 0; i < 2; i++) {
        int temp = t[i];
        t[i] = t[4 - i];
        t[4 - i] = temp;
    }
    for (int i = 0; i < 5; i++) {
        printf("%d ", t[i]);
    }
    printf("\n");
    return 0;
}
