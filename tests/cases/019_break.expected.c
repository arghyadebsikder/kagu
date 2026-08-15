#include <stdio.h>
#include <string.h>

int main(void) {
    int i;
    for (i = 0; i < 10; i = i + 1) {
        if (i == 5) {
            break;
        }
        printf("%d", i);
    }
    return 0;
}
