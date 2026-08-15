#include <stdio.h>
#include <string.h>

int jogfol(int a[], int n) {
    int s = 0;
    for (int i = 0; i < n; i++) {
        s += a[i];
    }
    return s;
}

int main(void) {
    int t[4] = {10, 20, 30, 40};
    printf("%d\n", jogfol(t, 4));
    return 0;
}
