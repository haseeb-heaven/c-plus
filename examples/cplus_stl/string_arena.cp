/* C+ STL 061: arena-policy owning string.
 *
 * The C++ form std::string<arena> name = "Haseeb"; has no literal C+ spelling
 * (no namespaces, no templates), so the memory policy is selected with the
 * constructor macro from stdlib/string_policy.hp:
 *     string name = string_arena("Haseeb");
 * Every byte comes from the thread DataStack inside one scope; the binary is
 * compiled with -DCPLUS_NO_HEAP and the hardened libc archive, so no direct
 * malloc/cplus_alloc/stdlib_alloc can hide in this source.  The C++-style
 * append/push_back/size/clear/empty/c_str APIs all stay intact.
 *
 * Build: build-alpha/c+ build examples/cplus_stl/string_arena.cp --default
 *        --no-werror --sanitize=none -DCPLUS_NO_HEAP -I. -o <bin>
 *        -- build/libc/libcplus_hardened.a
 * Expected stdout (exact):
 *   ARENA Haseeb SIZE 6 EMPTY 0
 *   APPEND Haseeb!! LEN 8 CSTR Haseeb!!
 *   CLEARED 0 1 0
 *   REWOUND 1 FAILURES 0
 */
#include "cplus/cplus.h"
#include "stdlib/error.hp"
#include "stdlib/datastack.hp"
#include "stdlib/scoped_mem.hp"
#include "stdlib/string_policy.hp"
#include "stdlib/no_heap.hp" /* policy macros AFTER the stdlib headers */

int main(void) {
    error e = error();
    stdlib_scoped_stack *ds = stdlib_scoped_stack_current(&e);
    size_t baseline;
    int failures = 0;
    if (ds == (stdlib_scoped_stack *)0) {
        println("FAILED datastack");
        return 2;
    }
    baseline = (size_t)((*ds).top - (*ds).base);
    stdlib_set_error_callback((stdlib_error_callback)0);
    {
        stdlib_scratch_scope frame = stdlib_scratch_scope(ds);
        string name = string_arena("Haseeb");
        println("ARENA", name.c_str(), "SIZE", name.size(), "EMPTY", name.empty());
        if (name.append("!") != 0 || name.push_back('!') != 0)
            ++failures;
        println("APPEND", name.c_str(), "LEN", name.len(), "CSTR", name.c_str());
        name.clear();
        println("CLEARED", name.size(), name.empty(), (int)name.c_str()[0]);
        name.drop();
        frame.drop();
    }
    println("REWOUND", (size_t)((*ds).top - (*ds).base) == baseline,
            "FAILURES", failures);
    return failures == 0 ? 0 : 1;
}
