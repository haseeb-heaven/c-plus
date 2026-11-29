/* Issue #250 part G: one translation unit including both library families.
 *
 * CHECKED `_s`: runtime/include/cplus/cplus.h plus the 13 self-contained
 * headers in the stdlib/safe directory. safe_c.h is deliberately excluded:
 * it force-includes libc/install-include/cplus_libc.h, whose cplus_*
 * declarations are documented as colliding with the runtime header in
 * docs/stdlib/MIGRATION_250_NAME_AUDIT.md (N9-N13).
 *
 * MODERN: the 33 stdlib headers with the hp extension that need no external
 * SDK. The 15 headers requiring SDL3/curl/libuv/miniaudio/FFmpeg/yyjson/stb/
 * Nuklear are outside
 * this source-only name/ABI audit; they are still scanned by the static macro
 * intersection check in run_name_collision.sh.
 *
 * no_heap.hp is included but inert: its policy macros require -DCPLUS_NO_HEAP,
 * which is intentionally not set here (see N1-N7 in the audit document).
 */
#include "cplus/cplus.h"
#include "stdlib/safe/safe_alloc.h"
#include "stdlib/safe/safe_diag.h"
#include "stdlib/safe/safe_error.h"
#include "stdlib/safe/safe_except.h"
#include "stdlib/safe/safe_ext_mem.h"
#include "stdlib/safe/safe_format.h"
#include "stdlib/safe/safe_io.h"
#include "stdlib/safe/safe_log.h"
#include "stdlib/safe/safe_memory.h"
#include "stdlib/safe/safe_platform.h"
#include "stdlib/safe/safe_runtime.h"
#include "stdlib/safe/safe_stats.h"
#include "stdlib/safe/safe_string.h"
#include "stdlib/alloc_iface.hp"
#include "stdlib/alloc_policy.hp"
#include "stdlib/allocator.hp"
#include "stdlib/arena.hp"
#include "stdlib/cli.hp"
#include "stdlib/collections.hp"
#include "stdlib/ctl_span.hp"
#include "stdlib/datastack.hp"
#include "stdlib/error.hp"
#include "stdlib/file.hp"
#include "stdlib/fs.hp"
#include "stdlib/gameeng.hp"
#include "stdlib/cplus_stack.hp"
#include "stdlib/gsl_adapt.hp"
#include "stdlib/io.hp"
#include "stdlib/lifetime_adapt.hp"
#include "stdlib/log.hp"
#include "stdlib/math3d.hp"
#include "stdlib/memory.hp"
#include "stdlib/mempool.hp"
#include "stdlib/mesh3d.hp"
#include "stdlib/net.hp"
#include "stdlib/no_heap.hp"
#include "stdlib/scene3d.hp"
#include "stdlib/scoped_mem.hp"
#include "stdlib/sqldb.hp"
#include "stdlib/string.hp"
#include "stdlib/thread.hp"
#include "stdlib/time.hp"
#include "stdlib/vector.hp"
#include "stdlib/view_lifetime.hp"
#include "stdlib/web.hp"
#include "stdlib/widgets.hp"

int main(void) { return 0; }
