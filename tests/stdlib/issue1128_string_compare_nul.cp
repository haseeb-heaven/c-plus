/* Issue #1128 regression: string::compare reads the stored byte count, so an
 * embedded NUL never makes a longer string compare equal to its prefix. */
#include <stdio.h>
#include "cplus/cplus.h"
#include "stdlib/string.hp"

static int checks = 0;
static int failed = 0;

static void ck(int cond, const char *tag) {
    checks++;
    if (!cond) {
        failed++;
        printf("FAIL %s\n", tag);
    }
}

int main(void) {
    string s = string("");
    string plain = string("abc");
    int rc = s.append_bytes("a\0b", 3u);

    ck(rc == 0, "append_bytes_rc");
    ck(s.size() == 3u, "size_three");
    ck(s.equals("a") == 0, "equals_prefix_false");
    ck(s.compare("a") > 0, "compare_prefix_positive");
    ck(s.compare("abc") < 0, "compare_abc_negative");
    ck(s.compare("") > 0, "compare_empty_positive");
    ck(plain.compare("abc") == 0, "compare_equal_plain");
    ck(plain.compare("abd") < 0, "compare_less_plain");
    ck(plain.compare("ab") > 0, "compare_longer_plain");

    s.drop();
    plain.drop();
    printf("ISSUE1128 %d %d\n", checks, failed);
    return failed == 0 ? 0 : 1;
}
