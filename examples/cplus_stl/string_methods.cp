/* C+ STL 062: modern methods on a DataStack-backed owning string.
 *
 * Exercises push, trim, replace, len, contains, starts_with, ends_with,
 * remove, first, last and is_empty.  No internal allocation primitive, no
 * manual buffer, no separate string engine: every method is additive on
 * stdlib/string.hp.
 *
 * Expected stdout (exact):
 *   INIT 16 0 32 32
 *   QUERY 1 1 1
 *   TRIM Hello, world 12
 *   REPLACE 1 Hello, C+
 *   PUSH 0 0 Hello, C+! Yes
 *   REMOVE 1 Hello, C+!
 *   FINAL 10 H ! 0 0
 */
#include "cplus/cplus.h"
#include "stdlib/error.hp"
#include "stdlib/datastack.hp"
#include "stdlib/scoped_mem.hp"
#include "stdlib/string_policy.hp"
#include "stdlib/no_heap.hp"

int main(void) {
    error e = error();
    stdlib_scoped_stack *ds = stdlib_scoped_stack_current(&e);
    int failures = 0;
    if (ds == (stdlib_scoped_stack *)0) {
        println("FAILED datastack");
        return 2;
    }
    stdlib_set_error_callback((stdlib_error_callback)0);
    {
        stdlib_scratch_scope frame = stdlib_scratch_scope(ds);
        string text = string_arena("  Hello, world  ");
        println("INIT", text.len(), text.is_empty(), (int)text.first(),
                (int)text.last());
        println("QUERY", text.contains("world"), text.starts_with("  Hello"),
                text.ends_with("world  "));
        text.trim();
        println("TRIM", text.c_str(), text.len());
        println("REPLACE", text.replace("world", "C+"), text.c_str());
        println("PUSH", text.push_back('!'), text.push(" Yes"), text.c_str());
        println("REMOVE", text.remove(" Yes"), text.c_str());
        println("FINAL", text.len(), text.first(), text.last(), text.empty(),
                text.is_empty());
        text.drop();
        frame.drop();
    }
    return failures == 0 ? 0 : 1;
}
