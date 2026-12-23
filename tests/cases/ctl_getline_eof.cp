/* Issue #287: getline() returns an empty string at end of input instead of
 * failing, so a read loop can terminate deterministically. */
#include "stdlib/ctl/string.hp"

int main(void) {
    string<arena> first;
    string<arena> tail;

    getline(first);
    getline(tail);

    println("first=[", first.c_str(), "] len=", first.size());
    println("tail=[", tail.c_str(), "] len=", tail.size());
    return 0;
}
