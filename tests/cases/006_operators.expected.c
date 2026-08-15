#include <stdio.h>
#include <string.h>

int main(void) {
    int y = 1 > 0 && 2 <= 3 || !(4 == 5);
    printf("%d", y);
    return 0;
}
