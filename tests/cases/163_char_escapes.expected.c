#include <stdio.h>

int main(void) {
    char nl = '\n';
    char tab = '\t';
    char bs = '\\';
    char sq = '\'';
    char nul = '\0';
    int a = nl;
    int b = tab;
    int c = bs;
    int d = sq;
    int e = nul;
    printf("%d %d %d %d %d\n", a, b, c, d, e);
    return 0;
}
