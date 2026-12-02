#include "stdlib/ctl/array.hp"

int main(void) {
    array<int, 3, stack> nums = {10, 20, 30};
    println("len={} first={} mid={} last={}", nums.length(), nums.front(), nums.at(1), nums.back());
    return 0;
}
