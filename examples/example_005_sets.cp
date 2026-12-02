#include "stdlib/ctl/set.hp"

int main(void) {
    set<int, arena> ids;
    ids.insert(10);
    ids.insert(20);
    ids.insert(10);
    println("len={} has20={}", ids.length(), ids.contains(20));
    return 0;
}
