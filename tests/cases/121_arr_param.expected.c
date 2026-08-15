#include <stdio.h>
#include <string.h>

int jogfol(int a[], int n) {
    int s = 0;
    for (int i = 0; i < n; i++) {
        s += a[i];
    }
    return s;
}

int prothom_bodlao(int a[]) {
    a[0] = 99;
    return 0;
}

int main(void) {
    int t[4] = {1, 2, 3, 4};
    printf("%d\n", jogfol(t, 4));
    prothom_bodlao(t);
    printf("%d\n", t[0]);
    return 0;
}
