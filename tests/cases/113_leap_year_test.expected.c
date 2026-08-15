#include <stdio.h>
#include <string.h>

int main(void) {
    int year = 2024;
    if (year % 4 == 0 && !(year % 100 == 0) || year % 400 == 0) {
        printf("Leap year\n");
    } else {
        printf("Not leap year\n");
    }
    return 0;
}
