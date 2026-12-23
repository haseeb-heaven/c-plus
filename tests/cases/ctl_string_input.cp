/* Issue #287: token and line reads into managed CTL strings for the arena
 * and stack policies, plus empty-line, long-input and scalar regression. */
#include "stdlib/ctl/string.hp"

int main(void) {
    string<arena> a;
    string<stack> b;
    string<arena> l1;
    string<stack> l2;
    string<arena> blank;
    string<arena> longtok;
    int n = 0;
    double d = 0.0;
    char buf[16];

    scan(a);
    scan(b);
    getline(l1);
    getline(l2);
    getline(blank);
    scan(longtok);
    scan(n, d, buf);

    println("a=[", a.c_str(), "] len=", a.size());
    println("b=[", b.c_str(), "] len=", b.size());
    println("l1=[", l1.c_str(), "] len=", l1.size());
    println("l2=[", l2.c_str(), "] len=", l2.size());
    println("blank=[", blank.c_str(), "] len=", blank.size());
    println("long len=", longtok.size(), "first=", longtok.get(0),
            "last=", longtok.last());
    println("scalar n=", n, "d=", d, "buf=[", buf, "]");
    return 0;
}
