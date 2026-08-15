#include <stdio.h>
#include <string.h>

int copy(int dst[], int src[], int n) {
    for (int i = 0; i < n; i++) {
        dst[i] = src[i];
    }
    return 0;
}

int main(void) {
    int s[3] = {7, 8, 9};
    int d[3];
    copy(d, s, 3);
    printf("%d %d %d\n", d[0], d[1], d[2]);
    return 0;
}
