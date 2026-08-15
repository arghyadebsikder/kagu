#include <stdio.h>
#include <string.h>

int main(void) {
    int t[5] = {10, 20, 30, 40, 50};
    int sum = 0;
    for (int i = 0; i < 5; i++) {
        sum += t[i];
    }
    printf("Jogfol: %d\n", sum);
    return 0;
}
