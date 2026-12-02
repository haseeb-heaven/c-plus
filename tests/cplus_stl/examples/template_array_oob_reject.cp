#include "stdlib/ctl/array.hp"

int main(void) {
    array<int, 3> readings = {10, 20, 30};
    size_t item_count = readings.length();
    int bad = readings.at(item_count + 1);
    (void)bad;
    return 0;
}
