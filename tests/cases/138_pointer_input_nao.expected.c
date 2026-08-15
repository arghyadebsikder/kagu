#include <stdio.h>
#include <string.h>

int main(void) {
    int x = 0;
    int *p = &x;
    scanf("%d", p);
    printf("Paoa geche: %d\n", x);
    return 0;
}
