/* #326: a hashed set has no content hash for a managed string element, so the
 * front end must name the limitation instead of failing in the backend. */
#include "stdlib/ctl/map.hp"
#include "stdlib/ctl/string.hp"

int main(void) {
    unordered_set<string<arena>, data_stack> words;
    words.insert("alpha");
    println("size {}", words.size());
    return 0;
}
