/* Issue #247: the CPLUS-REALLOC diagnostic must explain how to handle a
 * failed realloc instead of just naming the managed helper. */
#include <stdlib.h>
int main(void) {
    int *arr = malloc(40);
    if (!arr) return 1;
    arr = realloc(arr, 1000);
    free(arr);
    return 0;
}
