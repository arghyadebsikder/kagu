#include <stdio.h>
#include <string.h>

int main(void) {
    int n;
    scanf("%d", &n);
    int t[100];
    int sum = 0;
    for (int i = 0; i < n; i++) {
        scanf("%d", &t[i]);
        sum += t[i];
    }
    printf("%d\n", sum);
    return 0;
}
