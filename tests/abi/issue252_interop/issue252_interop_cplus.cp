/* The C+ side of the issue #252 interop lab.
 * Compiled ONLY with ./build/c+ build --strict --sanitize=none.
 *
 * Strict-mode constraints honoured (mirrors tests/abi/c_to_cp):
 *   - no subscripting of a pointer parameter with unverifiable extent;
 *     elements are read with __builtin_memcpy on a walking pointer,
 *   - no variable division or modulo,
 *   - no non-literal format strings,
 *   - globally unique helper/local names,
 *   - no field named .len (reserved by C+ managed-length).
 *
 * i252_cp_add deliberately delegates to the C TU's i252_c_sum so that the
 * executable also exercises a C+ -> C call across the plain-C ABI.
 */
#include "issue252_interop_shared.h"

#include <string.h>

int32_t i252_cp_add(int32_t a, int32_t b)
{
    int32_t pair[2];
    int32_t acc = 0;
    pair[0] = a;
    pair[1] = b;
    if (i252_c_sum(pair, 2, &acc) != I252_OK)
        return -1;
    return acc;
}

int32_t i252_cp_sum_safe(const int32_t *src, size_t n, int32_t *out)
{
    size_t  k;
    int32_t acc = 0;
    if (src == (const int32_t *)0 || out == (int32_t *)0)
        return I252_ERR_NULL;
    for (k = 0; k < n; ++k) {
        int32_t elem = 0;
        __builtin_memcpy(&elem, src + k, sizeof(elem));
        acc += elem;
    }
    *out = acc;
    return I252_OK;
}

int32_t i252_cp_layout(i252_layout *out)
{
    if (out == (i252_layout *)0)
        return I252_ERR_NULL;
    out->record_size  = sizeof(i252_record);
    out->record_align = __alignof__(i252_record);
    out->off_i        = offsetof(i252_record, i);
    out->off_u        = offsetof(i252_record, u);
    out->off_d        = offsetof(i252_record, d);
    out->off_p        = offsetof(i252_record, p);
    out->off_n        = offsetof(i252_record, n);
    out->off_q        = offsetof(i252_record, q);
    out->off_tag      = offsetof(i252_record, tag);
    out->pointer_size = sizeof(void *);
    return I252_OK;
}

i252_record i252_cp_bump(i252_record rec, int32_t delta)
{
    rec.i += delta;
    rec.q += (int64_t)delta;
    return rec;
}
