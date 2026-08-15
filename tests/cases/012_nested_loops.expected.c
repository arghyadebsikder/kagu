#include <stdio.h>
#include <string.h>

int main(void) {
    int i;
    for (i = 0; i < 2; i = i + 1) {
        int j = 0;
        while (j < 2) {
            printf("%d%d", i, j);
            j = j + 1;
        }
    }
    return 0;
}
