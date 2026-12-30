#include <stdio.h>

int main(void) {
    int n = 0;
    int shift = 0;
    printf("Koyti okkhor? \n");
    fflush(stdout);
    scanf("%d", &n);
    printf("Shift koto? \n");
    fflush(stdout);
    scanf("%d", &shift);
    char buf[50];
    printf("Okkhor gulo dao: \n");
    for (int i = 0; i < n; i++) {
        scanf(" %c", &buf[i]);
    }
    printf("Aashol: ");
    for (int i = 0; i < n; i++) {
        printf("%c", buf[i]);
    }
    printf("\n");
    for (int i = 0; i < n; i++) {
        char c = buf[i];
        if (c >= 'a' && c <= 'z') {
            int offset = c - 'a';
            int shifted = (offset + shift) % 26;
            buf[i] = 'a' + shifted;
        } else if (c >= 'A' && c <= 'Z') {
            int offset = c - 'A';
            int shifted = (offset + shift) % 26;
            buf[i] = 'A' + shifted;
        }
    }
    printf("Cipher: ");
    for (int i = 0; i < n; i++) {
        printf("%c", buf[i]);
    }
    printf("\n");
    return 0;
}
