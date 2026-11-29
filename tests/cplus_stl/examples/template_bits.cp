#include "cplus/cplus.h"
#include "stdlib/cplus_stl/template_runtime.hp"

int main(void) {
    std::bit_vector<arena> bits;
    bits.push(true);
    bits.push(false);
    bits.push(true);
    bits.insert(1, true);
    int ok = bits.len() == 4u && bits.get(0) && bits.get(1) &&
             !bits.get(2) && bits.get(3) && bits.find(true) == 0 &&
             bits.contains(false) && bits.erase(1) == 0 && bits.len() == 3u &&
             !bits.get(1) && bits.get(2);
    bits.set(1, false);
    ok = ok && !bits.get(1) && bits.pop() && bits.len() == 2u;
    printf("BITS %d\n", ok);
    return 0;
}
