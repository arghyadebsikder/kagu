#include <stdio.h>
#include <stdlib.h>

static void _bnl_div_zero(int line) {
    fprintf(stderr, "--- bhul (1) ---\nLine %d:1    shunno diye bhag kora jabe na.\n", line);
    exit(1);
}

static float _bnl_div_float(float a, float b, int line) {
    if (b == 0.0f) _bnl_div_zero(line);
    return a / b;
}

int main(void) {
    float a = 1.5;
    float b;
    scanf("%f", &b);
    printf("%.2f", _bnl_div_float(a, b, 5));
    return 0;
}
