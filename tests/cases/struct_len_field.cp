/* `x.len` is a C+ length property only for arrays/managed pointers.  An
 * ordinary struct field named len must stay a plain member access. */
#include <stdio.h>

typedef struct {
    int *data;
    int len;
} Slice;

int main(void) {
    int values[3] = {1, 2, 3};
    Slice slice = {values, 3};
    printf("%d %d\n", slice.data[1], slice.len);
    return slice.len == 3 ? 0 : 1;
}
