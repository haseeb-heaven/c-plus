/* Issue #277: inplace_vector edge cases and opaque shim validation.
 * Every shim entry must tolerate a NULL/opaque handle and out-of-range
 * indices, and the C+ wrapper must report empty front/back failures without
 * writing through an invalid pointer. */
#include "cplus/cplus.h"
#include "stdlib/cplus_stl/inplace_vector.hp"

int main(void) {
    void * CPLUS_NULLABLE null_handle = (void *)0;

    /* NULL/opaque handle: no shim call may dereference the handle. */
    seq_inplace_vector_push_back(null_handle, 1);
    seq_inplace_vector_pop_back(null_handle);
    seq_inplace_vector_insert(null_handle, 0u, 1);
    seq_inplace_vector_erase(null_handle, 0u);
    seq_inplace_vector_fill(null_handle, 1);
    seq_inplace_vector_clear(null_handle);
    if (seq_inplace_vector_size(null_handle) != 0u) return 1;
    if (seq_inplace_vector_at(null_handle, 0u) != 0) return 2;

    void *handle = seq_inplace_vector_create();
    if (handle == (void *)0) return 3;

    /* Empty container: indexed access and erasure are rejected. */
    if (seq_inplace_vector_at(handle, 0u) != 0) return 4;
    seq_inplace_vector_erase(handle, 0u);
    seq_inplace_vector_insert(handle, 1u, 9);
    if (seq_inplace_vector_size(handle) != 0u) return 5;

    /* Valid mutation still works after the guards. */
    seq_inplace_vector_push_back(handle, 5);
    if (seq_inplace_vector_size(handle) != 1u) return 6;
    if (seq_inplace_vector_at(handle, 0u) != 5) return 7;
    if (seq_inplace_vector_at(handle, 1u) != 0) return 8;

    seq_inplace_vector_insert(handle, 1u, 7);
    if (seq_inplace_vector_size(handle) != 2u) return 9;
    if (seq_inplace_vector_at(handle, 1u) != 7) return 10;

    seq_inplace_vector_erase(handle, 0u);
    if (seq_inplace_vector_size(handle) != 1u) return 11;
    if (seq_inplace_vector_at(handle, 0u) != 7) return 12;

    seq_inplace_vector_fill(handle, 3);
    if (seq_inplace_vector_size(handle) != 16u) return 13;
    if (seq_inplace_vector_at(handle, 15u) != 3) return 14;

    seq_inplace_vector_clear(handle);
    if (seq_inplace_vector_size(handle) != 0u) return 15;

    /* C+ wrapper: empty front/back must fail and leave the out slot intact. */
    inplace_vector fixed = inplace_vector(16, CPLUS_STL_STACK);
    int sentinel = 42;
    if (fixed.front(&sentinel) != -1 || sentinel != 42) return 16;
    if (fixed.back(&sentinel) != -1 || sentinel != 42) return 17;
    if (fixed.pop(&sentinel) != -1 || sentinel != 42) return 18;
    fixed.fill(9);
    fixed.clear();
    if (!fixed.empty()) return 19;

    println("SEQ_INPLACE_HARDEN_OK");
    return 0;
}
