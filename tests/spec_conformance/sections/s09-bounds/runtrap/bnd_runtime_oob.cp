/* spec: BND-2 -- an out-of-range index that the analysis cannot disprove is
 * caught at run time: the program traps with exit 134 and a named message. */
#include <stdio.h>

int main(int argc, char **argv) {
    int values[4];
    values[argc + 6] = 1;
    printf("%d\n", values[0]);
    return 0;
}
