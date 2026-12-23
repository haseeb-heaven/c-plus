/* Issue #287: scan() into a managed string reports a deterministic I/O
 * failure when input ends before a token is available, matching the scalar
 * and char-buffer scanners. */
#include "stdlib/ctl/string.hp"

int main(void) {
    string<arena> tok;
    if (!freopen("/dev/null", "r", stdin)) return 3;
    scan(tok);
    return 0;
}
