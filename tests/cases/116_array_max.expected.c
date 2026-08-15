#include <stdio.h>
#include <string.h>

int main(void) {
    int t[5] = {12, 45, 7, 89, 23};
    int max = t[0];
    for (int i = 1; i < 5; i++) {
        if (t[i] > max) {
            max = t[i];
        }
    }
    printf("%d\n", max);
    return 0;
}
