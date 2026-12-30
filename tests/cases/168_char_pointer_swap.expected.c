#include <stdio.h>

int bodlao(char *a, char *b) {
    char tmp = *a;
    *a = *b;
    *b = tmp;
    return 0;
}

int main(void) {
    char x = 'P';
    char y = 'Q';
    printf("%c%c\n", x, y);
    bodlao(&x, &y);
    printf("%c%c\n", x, y);
    return 0;
}
