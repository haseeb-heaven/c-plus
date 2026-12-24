/* MUST BE REJECTED in STRICT mode.
 *
 * A non-literal format string at the printf FFI boundary is an injection
 * surface.  build/c+ -fsyntax-only --strict must fail with
 * "[CPLUS-FFI] format string is not a string literal". */
#include <stdio.h>

int main(void)
{
    const char *fmt = "i252 unsafe format\n";
    printf(fmt);
    return 0;
}
