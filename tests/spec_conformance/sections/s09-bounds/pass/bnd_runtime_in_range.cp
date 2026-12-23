/* spec: BND-2 -- an index the analysis cannot prove is checked at run time and
 * an in-range value runs normally. */
#include <stdio.h>

int main(int argc, char **argv) {
    int values[4] = {10, 20, 30, 40};
    values[argc] = 99;
    printf("ok %d\n", values[1]);
    return 0;
}
