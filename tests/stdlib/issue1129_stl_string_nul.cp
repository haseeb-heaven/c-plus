/* Issue #1129 regression: managed string<policy> find/rfind/contains/equals/
 * compare read the stored byte window instead of stopping at an embedded NUL. */
#include <stdio.h>
#include "cplus/cplus.h"
#include "stdlib/ctl/string.hp"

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
    string<arena> s = "a";

    s.push('\0');
    s.append("bc");
    ck(s.size() == 4u, "size_four");
    ck(s.find("bc") == 2, "find_bc");
    ck(s.rfind("bc") == 2, "rfind_bc");
    ck(s.find_from("bc", 0u) == 2, "find_from_bc");
    ck(s.contains("bc") == 1, "contains_bc");
    ck(s.find("a") == 0, "find_a");
    ck(s.rfind("a") == 0, "rfind_a");
    ck(s.find("ac") == -1, "find_ac_absent");
    ck(s.contains("ac") == 0, "contains_ac_false");
    ck(s.equals("a") == 0, "equals_prefix_false");
    ck(s.compare("a") == 0, "compare_prefix_false");
    s.drop();
    printf("ISSUE1129 %d %d\n", checks, failed);
    return failed == 0 ? 0 : 1;
}
