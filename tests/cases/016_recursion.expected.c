#include <stdio.h>
#include <string.h>

int fact(int n) {
    if (n <= 1) {
        return 1;
    }
    return n * fact(n - 1);
}

int main(void) {
    printf("%d", fact(5));
    return 0;
}
Read file 'D:\compiler project\tests\cases\016_recursion.bnl', length: 126 bytes
