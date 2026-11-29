#include "cplus/cplus.h"
int main(void) {
    try {
        try { throw "inner boom"; }
        catch (Exception e) { print("inner", e.code, e.message); throw; }
    } catch (Exception e) { print("outer", e.code, e.message); }
    print("done"); return 0;
}
