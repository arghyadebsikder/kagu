#include <stdio.h>
#include <string.h>

int id(int x) {
    return x;
}

int main(void) {
    printf("%d", id(5));
    return 0;
}
