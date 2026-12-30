#include <stdio.h>

char boro(char a) {
    if (a >= 'a' && a <= 'z') {
        return a - 32;
    }
    return a;
}

int main(void) {
    char c = 'g';
    char u = boro(c);
    printf("%c", u);
    printf("\n");
    return 0;
}
