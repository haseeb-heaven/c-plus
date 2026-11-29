/* One-time TLS definition for the C+ STL sequence extensions.
 * The C+ runtime keeps the thread DataStack in a translation unit of its own;
 * a header-only extension cannot define it without duplicate symbols.  The
 * gate builds this file once and links the object into every example.
 */
#include "cplus/cplus.h"
#include "stdlib/datastack.hp"

__thread stdlib_datastack stdlib_tls_datastack;
