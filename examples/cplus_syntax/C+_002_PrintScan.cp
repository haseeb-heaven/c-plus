/* C+ syntax 002: print()/scan() builtins - no format string, no '&'.
 * Expected output (stdin: "demo"):
 *   label= demo n= 42 ratio= 2.5
 *   flag 1 char A
 */
#include "cplus/cplus.h"
int main(void) {
    char label[16];
    scan(label);                     /* no '&', no %s */
    int n = 42;
    double ratio = 2.5;
    _Bool flag = 1;
    char ch = 'A';
    print("label=", label, "n=", n, "ratio=", ratio);
    print("flag", flag, "char", ch);
    return 0;
}
