/* C+_032_NestedTryCatch.cp - ADVANCED: nested try frames with one handler
 * per frame. The inner handler rethrows the caught Exception and the outer
 * handler receives the same code, so both frames stay independent.
 * Build: c+ <file> --default --sanitize=none -o /tmp/syn
 * Expected stdout (exact):
 *   NEST enter
 *   NEST inner 41
 *   NEST outer 41
 *   NEST leave
 */
#include "cplus/cplus.h"

int main(void) {
    println("NEST enter");
    try {
        try {
            throw 41;
        } catch (Exception inner_exception) {
            println("NEST inner", inner_exception.code);
            throw;
        }
    } catch (Exception outer_exception) {
        println("NEST outer", outer_exception.code);
    }
    println("NEST leave");
    return 0;
}
