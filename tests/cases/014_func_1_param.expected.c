Read file 'D:\compiler project\tests\cases\014_func_1_param.bnl', length: 62 bytes
#include <stdio.h>
#include <string.h>

int id(int x) {
    return x;
}

int main(void) {
    printf("%d", id(5));
    return 0;
}
