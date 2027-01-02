/* Issue #1102 regression: push_back('\0') and read_line() keep NUL bytes. */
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
    string s = string("ab");
    int rc = s.push_back('\0');

    ck(rc == 0, "push_rc");
    ck(s.size() == 3u, "push_size_three");
    ck(s.at(2) == '\0', "push_nul_byte");
    s.drop();

    string line = string("");
    int lrc = line.read_line();
    ck(lrc == 0, "read_line_rc");
    ck(line.size() == 4u, "read_line_size_four");
    ck((unsigned char)line.at(0) == 65u, "byte0_A");
    ck((unsigned char)line.at(1) == 0u, "byte1_nul");
    ck((unsigned char)line.at(2) == 66u, "byte2_B");
    ck((unsigned char)line.at(3) == 67u, "byte3_C");
    line.drop();

    printf("ISSUE1102 %d %d\n", checks, failed);
    return failed == 0 ? 0 : 1;
}
