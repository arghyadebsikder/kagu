#include <stdio.h>

int main(void) {
    char buf[5];
    for (int j = 0; j < 5; j++) {
        scanf(" %c", &buf[j]);
    }
    for (int k = 0; k < 5; k++) {
        printf("%c", buf[k]);
    }
    printf("\n");
    return 0;
}
