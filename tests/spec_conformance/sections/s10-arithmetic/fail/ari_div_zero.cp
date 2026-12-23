/* spec: ARI-2 -- division by a known zero is rejected. */
#include <stdio.h>

int main(void) {
    int zero = 0;
    int value = 10 / zero;
    printf("%d\n", value);
    return 0;
}
