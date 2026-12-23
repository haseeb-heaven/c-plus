/* spec: LIB-2 -- a CTL map keyed by a managed string compares keys by
 * content. */
#include "stdlib/ctl/map.hp"
#include "stdlib/ctl/string.hp"

int main(void) {
    map<string<arena>, int, data_stack> counts;
    counts.insert("apple", 1);
    counts.insert("pear", 2);
    println("apple {} pear {} missing {}",
            counts.at("apple"), counts.at("pear"), counts.contains("fig"));
    return 0;
}
