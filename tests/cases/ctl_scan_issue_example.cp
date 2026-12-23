/* Issue #287: the reported example verbatim.  It must compile and read the
 * token into managed storage without any C character-buffer workaround. */
#include "stdlib/ctl/string.hp"

int main(void) {
    string<arena> greeting;
    scan(greeting);
    greeting.append(", world");
    println(greeting);
    return 0;
}
