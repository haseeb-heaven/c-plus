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
    print("start");
    try {
        try {
            throw 42;
        } catch (Exception e) {
            print("inner", e.code);
        }
        print("middle");
        throw "boom";
    } catch (Exception e) {
        print("outer", e.code, e.message);
    }
    print("done");
    return 0;
}
