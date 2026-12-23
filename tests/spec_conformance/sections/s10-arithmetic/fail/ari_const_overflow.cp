/* spec: ARI-3 -- an overflow the host compiler folds is surfaced, not dropped. */
#include <stdio.h>

int main(void) {
    int value = 2147483647 + 1;
    printf("%d\n", value);
    return 0;
}
