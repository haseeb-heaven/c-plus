/* C+_031_TrySingleCatch.cp - BASIC: one try block guarded by a single
 * Exception handler. An integer throw reaches that handler and execution
 * resumes at the statement after the catch.
 * Build: c+ <file> --default --sanitize=none -o /tmp/syn
 * Expected stdout (exact):
 *   TRY before
 *   TRY caught 31 single-handler
 *   TRY after
 */
#include "cplus/cplus.h"

static void raise_single_code(void) {
    throw 31;
}

int main(void) {
    print("TRY before");
    try {
        raise_single_code();
        print("TRY unreachable");
    } catch (Exception caught_value) {
        print("TRY caught", caught_value.code, "single-handler");
    }
    print("TRY after");
    return 0;
}
