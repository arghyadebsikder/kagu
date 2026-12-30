#include <stdio.h>
#include <stdlib.h>

static void _bnl_div_zero(int line) {
    fprintf(stderr, "--- bhul (1) ---\nLine %d:1    shunno diye bhag kora jabe na.\n", line);
    exit(1);
}

static int _bnl_div_int(int a, int b, int line) {
    if (b == 0) _bnl_div_zero(line);
    return a / b;
}

int main(void) {
    int a = 10;
    int b;
    scanf("%d", &b);
    printf("%d", _bnl_div_int(a, b, 5));
    return 0;
}
