#include <stdio.h>
#include <string.h>

int main(void) {
    char a[100] = "apple";
    char b[100] = "apple";
    char c[100] = "banana";
    if (strcmp(a, b) == 0) {
        printf("a == b: shoman\n");
    } else {
        printf("a == b: alada\n");
    }
    if (strcmp(a, c) != 0) {
        printf("a != c: alada\n");
    } else {
        printf("a != c: shoman\n");
    }
    if (strcmp(a, "apple") == 0) {
        printf("a == literal: shoman\n");
    } else {
        printf("a == literal: alada\n");
    }
    if (strcmp("banana", c) == 0) {
        printf("literal == c: shoman\n");
    } else {
        printf("literal == c: alada\n");
    }
    if (strcmp(a, "banana") != 0) {
        printf("a != literal: alada\n");
    } else {
        printf("a != literal: shoman\n");
    }
    return 0;
}
