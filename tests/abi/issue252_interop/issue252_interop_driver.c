/* Ordinary C driver for the issue #252 interop lab.
 * Compiled with /usr/bin/clang, linked with /usr/bin/clang++ so the C++ object
 * is linked by the C++ driver while the driver itself remains plain C.
 * Every expected layout value is derived from sizeof/_Alignof/offsetof in this
 * TU; no golden layout constant is hard-coded.
 */
#include "issue252_interop_shared.h"

#include <stdio.h>
#include <string.h>

static int passed = 0;
static int failed = 0;

static void check(int ok, const char *what)
{
    if (ok) {
        ++passed;
        printf("OK   %s\n", what);
    } else {
        ++failed;
        printf("FAIL %s\n", what);
    }
}

static int same_layout(const i252_layout *a, const i252_layout *b)
{
    return a->record_size  == b->record_size  &&
           a->record_align == b->record_align &&
           a->off_i        == b->off_i        &&
           a->off_u        == b->off_u        &&
           a->off_d        == b->off_d        &&
           a->off_p        == b->off_p        &&
           a->off_n        == b->off_n        &&
           a->off_q        == b->off_q        &&
           a->off_tag      == b->off_tag      &&
           a->pointer_size == b->pointer_size;
}

int main(void)
{
    i252_layout local;
    i252_layout from_c;
    i252_layout from_cpp;
    i252_layout from_cplus;
    i252_record rec;
    i252_record bumped_c;
    i252_record bumped_cplus;
    int32_t     chain;

    local.record_size  = sizeof(i252_record);
    local.record_align = _Alignof(i252_record);
    local.off_i        = offsetof(i252_record, i);
    local.off_u        = offsetof(i252_record, u);
    local.off_d        = offsetof(i252_record, d);
    local.off_p        = offsetof(i252_record, p);
    local.off_n        = offsetof(i252_record, n);
    local.off_q        = offsetof(i252_record, q);
    local.off_tag      = offsetof(i252_record, tag);
    local.pointer_size = sizeof(void *);

    /* ---- C struct layout parity across all three translation units ------ */
    check(i252_c_layout(&from_c) == I252_OK, "layout: C call");
    check(i252_cpp_layout(&from_cpp) == I252_OK, "layout: C++ call");
    check(i252_cp_layout(&from_cplus) == I252_OK, "layout: C+ call");
    check(same_layout(&from_c, &local), "layout: C matches host sizeof/offsetof");
    check(same_layout(&from_cpp, &local), "layout: C++ matches host sizeof/offsetof");
    check(same_layout(&from_cplus, &local), "layout: C+ matches host sizeof/offsetof");
    check(same_layout(&from_c, &from_cpp), "layout: C == C++");
    check(same_layout(&from_c, &from_cplus), "layout: C == C+");
    check(same_layout(&from_cpp, &from_cplus), "layout: C++ == C+");

    /* ---- By-value calling-convention parity ---------------------------- */
    rec.i = 3;
    rec.u = 9;
    rec.d = 1.5;
    rec.p = (void *)&rec;
    rec.n = 4;
    rec.q = 11;
    rec.tag[0] = 1;
    rec.tag[1] = 2;
    rec.tag[2] = 3;

    bumped_c      = i252_c_bump(rec, 7);
    bumped_cplus  = i252_cp_bump(rec, 7);

    check(bumped_c.i == rec.i + 7 && bumped_c.q == rec.q + 7 &&
          bumped_c.u == rec.u && bumped_c.d == rec.d &&
          bumped_c.p == rec.p && bumped_c.n == rec.n &&
          bumped_c.tag[0] == rec.tag[0] && bumped_c.tag[2] == rec.tag[2],
          "callconv: C struct by value");
    check(bumped_cplus.i == rec.i + 7 && bumped_cplus.q == rec.q + 7 &&
          bumped_cplus.u == rec.u && bumped_cplus.d == rec.d &&
          bumped_cplus.p == rec.p && bumped_cplus.n == rec.n &&
          bumped_cplus.tag[0] == rec.tag[0] && bumped_cplus.tag[2] == rec.tag[2],
          "callconv: C+ struct by value");
    check(memcmp(&bumped_c, &bumped_cplus, sizeof(rec)) == 0,
          "callconv: C and C+ by-value results are byte-identical");
    check(rec.i == 3 && rec.u == 9 && rec.n == 4 && rec.q == 11,
          "callconv: caller struct unchanged by by-value calls");

    /* ---- Mixed C / C++ / C+ translation units in one executable -------- */
    chain = i252_c_chain(7, &from_c);
    check(chain == 33, "mixedTU: C -> C++ -> C+ -> C chain result");
    check(same_layout(&from_c, &local), "mixedTU: chain filled C layout view");

    printf("issue252_interop: %d/%d checks match\n", passed, passed + failed);
    return failed == 0 ? 0 : 1;
}
