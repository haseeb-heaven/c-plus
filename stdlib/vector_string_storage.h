/* Plain-C inline storage for stdlib/vector_string.hp.
 *
 * Kept as a .h (not .hp) on purpose: the C+ rewriter wraps array member
 * declarations in CPLUS_NONNULL, which is invalid C for an array member.
 * Plain .h includes are not rewritten, so these arrays stay literal C.
 * Include this header only after stdlib/string.hp has defined 'string' and
 * after CPLUS_VECTOR_STRING_CAPACITY / CPLUS_VECTOR_STRING_WORD_BYTES are
 * defined by stdlib/vector_string.hp.  No allocation happens here.
 */
#ifndef CPLUS_STD_VECTOR_STRING_STORAGE_H
#define CPLUS_STD_VECTOR_STRING_STORAGE_H

struct vector_string_slots {
    string items[CPLUS_VECTOR_STRING_CAPACITY];
    char bytes[CPLUS_VECTOR_STRING_CAPACITY][CPLUS_VECTOR_STRING_WORD_BYTES];
};

#endif /* CPLUS_STD_VECTOR_STRING_STORAGE_H */
