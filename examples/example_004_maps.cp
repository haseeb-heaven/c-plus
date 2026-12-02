#include "stdlib/ctl/map.hp"

int main(void) {
    map<int, int, arena> scores;
    scores.set(1, 95);
    scores.set(2, 88);
    println("has1={} score1={}", scores.contains(1), scores.at(1));
    return 0;
}
