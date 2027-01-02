/* Issue #1130 regression: span::slice leaves the caller Error intact when it
 * refuses an out-of-range slice, and clears it on a valid slice. */
#include <stdio.h>
#include "cplus/cplus.h"
#include "stdlib/io.hp"
#include "stdlib/error.hp"
#include "stdlib/cplus_stl_span.hp"

static int checks = 0;
static int failed = 0;

static void ck(int cond, const char *tag) {
    checks++;
    if (!cond) {
        failed++;
        printf("FAIL %s\n", tag);
    }
}

int main(void) {
    int arr[4] = {1, 2, 3, 4};
    span s = stl_span_borrow(arr, 4u, sizeof(int));
    Error e = Error();
    Error ok = Error();
    span bad = s.slice(3u, 4u, &e);
    span good = s.slice(1u, 2u, &ok);

    ck(bad.len() == 0u, "bad_len_zero");
    ck(e.ok() == 0, "refusal_not_ok");
    ck((int)e.code() == (int)CPLUS_EXIT_BOUNDS, "refusal_code_bounds");
    ck(e.category() == STDLIB_CATEGORY_RANGE, "refusal_category_range");
    ck(good.len() == 2u, "good_len_two");
    ck(ok.ok() == 1, "good_slice_ok");
    printf("ISSUE1130 %d %d\n", checks, failed);
    return failed == 0 ? 0 : 1;
}
