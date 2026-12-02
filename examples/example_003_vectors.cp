#include "stdlib/ctl/vector.hp"

int main(void) {
    vector<int, data_stack> items = {10, 20};
    items.push(30);
    println("len={} last={}", items.length(), items.at(2));
    return 0;
}
