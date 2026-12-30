#include <stdio.h>

char boro(char a) {
    return a;
}

int main(void) {
    char c = 'A';
    char buf[3] = {'a', 'b', 'c'};
    char *p = &c;
    printf("%c\n", c);
    return 0;
}
