/* C+ syntax 002: print(), println() and scan() builtins - no format string,
 * no '&'. print() writes its arguments without a trailing newline;
 * println() writes them and ends the line. scan() needs no '&' or placeholder.
 * Expected output (stdin: "demo"):
 *   label= demo n= 42 ratio= 2.5 flag true char A
 */
#include "cplus/cplus.h"
int main(void) {
    char label[16];
    scan(label);                     /* no '&', no %s */
    int n = 42;
    double ratio = 2.5;
    _Bool flag = 1;
    char ch = 'A';
    print("label=", label, "n=", n, "ratio=", ratio);  /* no newline */
    println(" flag", flag, "char", ch);               /* ends the line */
    return 0;
}
