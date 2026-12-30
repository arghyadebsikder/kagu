#include <stdio.h>

int main(void) {
    char c = 'a';
    scanf(" %c", &c);
    if (c >= 'a' && c <= 'z') {
        printf("lower\n");
    } else {
        printf("other\n");
    }
    char d = 'a';
    while (d <= 'e') {
        printf("%c", d);
        d++;
    }
    printf("\n");
    return 0;
}
