/* C+_034_CatchAll.cp - BASIC: a catch-all handler receives both integer
 * and string throws. C+ has one Exception type, so catch (...) and
 * catch (Exception e) both cover every thrown value.
 * Build: c+ <file> --default --sanitize=none -o /tmp/syn
 * Expected stdout (exact):
 *   ALL before
 *   ALL integer 91
 *   ALL text 1 catch-all-message
 *   ALL after
 */
#include "cplus/cplus.h"

static void raise_integer(void) {
    throw 91;
}

static void raise_text(void) {
    throw "catch-all-message";
}

int main(void) {
    println("ALL before");
    try {
        raise_integer();
    } catch (...) {
        println("ALL integer", 91);
    }
    try {
        raise_text();
    } catch (Exception caught_value) {
        println("ALL text", caught_value.code, caught_value.message);
    }
    println("ALL after");
    return 0;
}
