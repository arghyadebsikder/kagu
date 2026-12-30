#include <stdio.h>

int main(void) {
    int boyosh;
    printf("Tomar boyosh koto? ");
    fflush(stdout);
    scanf("%d", &boyosh);
    if (boyosh >= 18 && boyosh < 120) {
        printf("Tumi akta adult\n");
    } else {
        printf("Tumi akhono choto\n");
    }
    return 0;
}
