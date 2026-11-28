/* C+_006_TryCatch.cp - ADVANCED: try / catch / throw with Exception and a
 * nested try frame. Build: c+ <file> --default --sanitize=none -o /tmp/syn
 * Expected stdout (exact):
 *   start
 *   inner 42
 *   middle
 *   outer 1 boom
 *   done
 */
#include "cplus/cplus.h"

int main(void) {
    println("start");
    try {
        try {
            throw 42;
        } catch (Exception e) {
            println("inner", e.code);
        }
        println("middle");
        throw "boom";
    } catch (Exception e) {
        println("outer", e.code, e.message);
    }
    println("done");
    return 0;
}
