#include <stdio.h>
#include <string.h>

int main(void) {
    char a[100] = "original";
    char b[100];
    strncpy(b, a, 99);
    b[99] = '\0';
    printf("%s\n", b);
    strncpy(b, "modified", 99);
    b[99] = '\0';
    printf("%s\n", a);
    printf("%s\n", b);
    strncpy(a, b, 99);
    a[99] = '\0';
    printf("%s\n", a);
    return 0;
}
