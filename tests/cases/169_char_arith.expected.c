#include <stdio.h>

int main(void) {
    char c = 'a';
    c++;
    printf("%c", c);
    printf("\n");
    int offset = 'Z' - 'A';
    printf("%d", offset);
    printf("\n");
    char d = 'A';
    d += 4;
    printf("%c", d);
    printf("\n");
    return 0;
}
