/* Plain-C ABI contract for the issue #252 interoperability regression lab.
 *
 * This header is consumed by three independent translation units:
 *   - /usr/bin/clang   (ordinary C)
 *   - /usr/bin/clang++ (ordinary C++, extern "C" boundary exports)
 *   - ./build/c+       (C+ in --strict mode)
 * It deliberately contains no C+ syntax, no C+ headers and no C++-only types:
 * every declared type and signature is plain ISO C.  The lab proves that all
 * three compilers agree on these layouts and calling conventions when the
 * resulting objects are linked into one executable.
 *
 * Target layout (arm64-apple-darwin, LP64) asserted by every side at runtime:
 *   sizeof(i252_record) = 48, alignof = 8
 *   i @0, u @4, d @8, p @16, n @24, q @32, tag @40, sizeof(void*) = 8
 * The authoritative values are computed by the C driver from sizeof/offsetof;
 * no layout constant is hard-coded in the assertions.
 */
#ifndef ISSUE252_INTEROP_SHARED_H
#define ISSUE252_INTEROP_SHARED_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* C-compatible record exchanged by value and by pointer.  No ownership
 * metadata, no destructors: raw ISO C layout on both sides of every border. */
typedef struct i252_record {
    int32_t       i;
    uint32_t      u;
    double        d;
    void         *p;
    size_t        n;
    int64_t       q;
    unsigned char tag[3];
} i252_record;

/* Filled by each translation unit with its own view of that layout. */
typedef struct i252_layout {
    size_t record_size;
    size_t record_align;
    size_t off_i;
    size_t off_u;
    size_t off_d;
    size_t off_p;
    size_t off_n;
    size_t off_q;
    size_t off_tag;
    size_t pointer_size;
} i252_layout;

#define I252_OK        0
#define I252_ERR_NULL  1
#define I252_ERR_SIZE  2
#define I252_ERR_FIELD 3

/* Implemented by the C translation unit (issue252_interop_c.c). */
int32_t     i252_c_sum(const int32_t *src, size_t n, int32_t *out);
int32_t     i252_c_layout(i252_layout *out);
i252_record i252_c_bump(i252_record rec, int32_t delta);
int32_t     i252_c_chain(int32_t seed, i252_layout *out);

/* Implemented by the C++ translation unit (issue252_interop_cpp.cpp), but
 * exported with C linkage so they are callable from C and C+. */
int32_t i252_cpp_transform(int32_t seed, i252_layout *out);
int32_t i252_cpp_layout(i252_layout *out);

/* Implemented by the C+ translation unit (issue252_interop_cplus.cp). */
int32_t     i252_cp_add(int32_t a, int32_t b);
int32_t     i252_cp_sum_safe(const int32_t *src, size_t n, int32_t *out);
int32_t     i252_cp_layout(i252_layout *out);
i252_record i252_cp_bump(i252_record rec, int32_t delta);

#ifdef __cplusplus
}
#endif
#endif /* ISSUE252_INTEROP_SHARED_H */
