#include "stdlib/ctl/vector.hp"

static int sum_scoped(void) {
    vector<int, stack> tmp = {4, 5, 6};
    return tmp.at(0) + tmp.at(1) + tmp.at(2);
}

int main(void) {
    println("sum={}", sum_scoped());
    return 0;
}
