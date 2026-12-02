#include "stdlib/ctl/list.hp"

int main(void) {
    list<int, pool> tasks;
    tasks.push_back(1);
    tasks.push_back(2);
    tasks.push_front(0);
    println("len={} first={} last={}", tasks.length(), tasks.front(), tasks.back());
    return 0;
}
