#include <stdio.h>

int main(void) {
    int n = 0;
    char c = 'x';
    scanf("%d", &n);
    scanf(" %c", &c);
    printf("n=%d c=%c\n", n, c);
    return 0;
}
