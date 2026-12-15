/* Valid: an allocation extent with explicit casts
 * `calloc((size_t)w * (size_t)h, 1)` is guarded as one expression.  The
 * token-level guard once started after the leading cast, overlapping the
 * AST guard for the same `*` and splicing the two argument lists into
 * `size_mul(a, (), (b))`. */
#include <stdio.h>
#include <stdlib.h>

int main(void) {
    float advance = 5.7f;
    int bitmap_width = (int)advance + 4;
    int bitmap_height = (int)advance + 2;
    unsigned char *pixels = (unsigned char *)calloc(
        (size_t)bitmap_width * (size_t)bitmap_height, 1u);
    if (pixels == NULL)
        return 1;
    pixels[0] = 7;
    printf("%d\n", (int)pixels[0]);
    free(pixels);
    return 0;
}
