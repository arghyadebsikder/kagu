#include <stdio.h>

int main(void) {
    int n;
    printf("Array-er size koto? ");
    fflush(stdout);
    scanf("%d", &n);
    int talika[100];
    printf("Shongkha gulo dao:\n");
    for (int i = 0; i < n; i++) {
        printf("Shongkha %d: ", i + 1);
        fflush(stdout);
        scanf("%d", &talika[i]);
    }
    for (int i = 0; i < n - 1; i++) {
        for (int j = 0; j < n - 1 - i; j++) {
            if (talika[j] > talika[j + 1]) {
                int tmp = talika[j];
                talika[j] = talika[j + 1];
                talika[j + 1] = tmp;
            }
        }
    }
    printf("\nSajano talika (sorted array):\n");
    for (int i = 0; i < n; i++) {
        printf("%d ", talika[i]);
    }
    printf("\n");
    return 0;
}
