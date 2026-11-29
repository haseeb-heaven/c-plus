/* MUST BE ACCEPTED in STRICT mode.
 *
 * The safe counterpart of neg_pointer_subscript.cp: elements are copied out
 * of the pointer with __builtin_memcpy on a walking pointer, and the only
 * printf format is a string literal.  This proves the FFI gate is fail-closed
 * on the negative cases without rejecting provably safe boundary code. */
#include <stdio.h>

int i252_ffi_pos_sum(const int *p, int n)
{
    int total = 0;
    for (int i = 0; i < n; ++i) {
        int elem = 0;
        __builtin_memcpy(&elem, p + i, sizeof(elem));
        total += elem;
    }
    return total;
}

int main(void)
{
    int vals[2];
    int total = 0;
    vals[0] = 20;
    vals[1] = 22;
    total = i252_ffi_pos_sum(vals, 2);
    printf("i252 ffi safe boundary: %d\n", total);
    return total == 42 ? 0 : 1;
}
