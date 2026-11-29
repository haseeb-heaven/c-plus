/* The C++ side of the issue #252 interop lab.
 * Compiled ONLY with /usr/bin/clang++ -x c++.
 *
 * It is a genuine C++ translation unit: I252Accumulator is a real class with
 * an out-of-line member function, so nm shows a mangled C++ symbol.  Every
 * symbol that crosses the FFI boundary is nevertheless declared extern "C"
 * in the shared plain-C header and is exported unmangled.
 */
#include "issue252_interop_shared.h"

namespace {

class I252Accumulator {
public:
    explicit I252Accumulator(int32_t v) : value_(v) {}
    int32_t value() const { return value_; }
    int32_t doubled() const;
private:
    int32_t value_;
};

/* Out-of-line definition: proves this TU was compiled as C++ (mangled name)
 * while the exported boundary functions stay plain C. */
int32_t I252Accumulator::doubled() const { return value_ + value_; }

}  // namespace

/* External C++ linkage on purpose: nm must show a mangled __Z symbol from this
 * TU.  It is an internal implementation detail, never called across the FFI
 * boundary (the exported boundary functions below stay extern "C"). */
int32_t i252_cpp_impl_helper(int32_t v)
{
    return v + 1;
}

extern "C" int32_t i252_cpp_layout(i252_layout *out)
{
    if (out == 0)
        return I252_ERR_NULL;
    out->record_size  = sizeof(i252_record);
    out->record_align = alignof(i252_record);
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

extern "C" int32_t i252_cpp_transform(int32_t seed, i252_layout *out)
{
    I252Accumulator acc(seed);
    int32_t         vals[3];
    if (i252_cpp_impl_helper(0) != 1)
        return I252_ERR_FIELD;
    int32_t         cp_sum = 0;
    int32_t         c_sum  = 0;

    vals[0] = acc.value();
    vals[1] = i252_cp_add(acc.value(), 5);   /* C++ -> C+ */
    vals[2] = acc.doubled();

    if (i252_cp_sum_safe(vals, 3, &cp_sum) != I252_OK)  /* C++ -> C+ */
        return I252_ERR_NULL;
    if (i252_c_sum(vals, 3, &c_sum) != I252_OK)         /* C++ -> C */
        return I252_ERR_NULL;
    if (cp_sum != c_sum)
        return I252_ERR_FIELD;
    if (i252_cpp_layout(out) != I252_OK)
        return I252_ERR_NULL;
    return cp_sum;   /* seed 7 -> 7 + 12 + 14 = 33 */
}
