/* Issue #287: a token that outgrows the string's policy region is a
 * deterministic CPLUS_EXIT_RESOURCE failure, never a silent truncation.
 *
 * The reserve override must precede stdlib/ctl/string.hp.  In Safe mode the
 * driver prepends stdlib/cplus_stl/template_runtime.hp (which pulls in that
 * header) unless the source already includes it, so this test includes it
 * explicitly and shrinks the per-string region to 128 bytes.  A 2000-byte
 * token then exhausts the region mid-read. */
#define CPLUS_STL_STRING_RESERVE 128u
#include "stdlib/cplus_stl/template_runtime.hp"
#include <cplus/cplus.h>

int main(void) {
    string<arena> tok;
    FILE *f;
    size_t i;

    f = fopen("/tmp/cplus_ctl_scan_long_token.txt", "w");
    if (f == (FILE*)0) return 3;
    for (i = 0u; i < 2000u; ++i) fputc('z', f);
    fputc('\n', f);
    fclose(f);
    if (!freopen("/tmp/cplus_ctl_scan_long_token.txt", "r", stdin)) return 4;

    scan(tok);
    println("unreachable len=", tok.size());
    return 0;
}
