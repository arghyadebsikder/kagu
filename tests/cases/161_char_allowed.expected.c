#include <stdio.h>

int main(void) {
    int n = 'a';
    char c = 65;
    char d = 'a' + 1;
    c++;
    c %= 26;
    char buf[3];
    char *p = &c;
    return 0;
}
