/* spec: ARI-1 -- implicit and narrowing conversions keep their C17 meaning and
 * are not diagnosed. */
#include <stdio.h>

int main(void) {
    int wide = 300;
    unsigned char narrow = (unsigned char)wide;
    long scaled = narrow * 2L;
    printf("%d %ld\n", (int)narrow, scaled);
    return 0;
}
