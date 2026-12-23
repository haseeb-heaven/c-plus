/* spec: LIB-2 -- the CTL string class. */
#include <stdio.h>
#include "stdlib/string.hp"

int main(void) {
    string s = string("hello");
    printf("size %zu at1 %c\n", s.size(), s.at(1));
    return 0;
}
