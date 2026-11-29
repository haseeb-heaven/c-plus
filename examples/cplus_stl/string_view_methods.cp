/* C+ STL 063: borrowed string_view vocabulary, no allocation.
 *
 * A view returned by to_view() carries a lifetime token: after the owner
 * changes shape the content reads fail closed while len()/size() still report
 * the recorded window.  A direct literal view is caller-managed and never
 * retired.  Neither form allocates or frees any byte.
 *
 * Expected stdout (exact):
 *   VIEW 12 12 0 H d
 *   QUERY 1 1 1 1
 *   UTF8 1
 *   LIT 7 0 l l 1 1 1
 *   STALE 0 12 12 1 1 0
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
    if (ds == (stdlib_scoped_stack *)0) {
        println("FAILED datastack");
        return 2;
    }
    stdlib_set_error_callback((stdlib_error_callback)0);
    {
        stdlib_scratch_scope frame = stdlib_scratch_scope(ds);
        string owner = string_arena("Hello, world");
        string_view view = owner.to_view();
        println("VIEW", view.len(), view.size(), view.is_empty(), view.first(),
                view.last());
        println("QUERY", view.contains("world"), view.starts_with("Hello"),
                view.ends_with("world"), view.equals("Hello, world"));
        println("UTF8", view.is_valid_utf8());

        string_view literal = string_view("literal", 7);
        println("LIT", literal.len(), literal.is_empty(), literal.first(),
                literal.last(), literal.contains("tera"),
                literal.starts_with("lit"), literal.ends_with("ral"));

        owner.clear();
        println("STALE", view.is_live(), view.len(), view.size(),
                view.data() == (const char *)0, view.first() == 0,
                view.contains("world"));
        owner.drop();
        frame.drop();
    }
    return 0;
}
