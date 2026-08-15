#include <stdio.h>
#include <string.h>

int main(void) {
    int t[5];
    for (int i = 0; i < 5; i++) {
        t[i] = i * i;
    }
    for (int i = 0; i < 5; i++) {
        printf("%d ", t[i]);
    }
    printf("\n");
    return 0;
}
