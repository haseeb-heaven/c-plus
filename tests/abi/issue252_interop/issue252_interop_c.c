/* The C side of the issue #252 interop lab.
 * Compiled ONLY with /usr/bin/clang -- never with ./build/c+.
 *
 * i252_c_chain is the entry point of the mixed-TU call chain:
 *   C driver -> C chain -> C++ transform -> C+ add/sum -> C sum
 */
#include "issue252_interop_shared.h"

int32_t i252_c_sum(const int32_t *src, size_t n, int32_t *out)
{
    size_t  k;
    int32_t acc = 0;
    if (src == (const int32_t *)0 || out == (int32_t *)0)
        return I252_ERR_NULL;
    for (k = 0; k < n; ++k)
        acc += src[k];
    *out = acc;
    return I252_OK;
}

int32_t i252_c_layout(i252_layout *out)
{
    if (out == (i252_layout *)0)
        return I252_ERR_NULL;
    out->record_size  = sizeof(i252_record);
    out->record_align = _Alignof(i252_record);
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

i252_record i252_c_bump(i252_record rec, int32_t delta)
{
    rec.i += delta;
    rec.q += (int64_t)delta;
    return rec;
}

int32_t i252_c_chain(int32_t seed, i252_layout *out)
{
    /* C -> C++.  The C++ side continues through C+ and back into this TU. */
    return i252_cpp_transform(seed, out);
}
