/* Issue #272 regression: every wrapper the generator hands back must carry
 * the wrapper magic tag, not only wrappers built by find()/values().
 *
 * `vector<T>::pop()/pop_front()/at()` and `map<K, vector<T>>::get()` clone an
 * owned element and return it.  Before this test those wrappers had
 * `magic == 0`, so passing one back as the output of `map::find()` skipped the
 * documented release of the previous value and leaked the clone.
 *
 * The generated structs and fields are public, so the test asserts the
 * contract directly: the returned wrapper is tagged, `find()` releases the
 * previous clone only after the new clone succeeded, and a failed clone keeps
 * the previous value intact.
 */
#include "stdlib/ctl/ctl.hp"
#include <stdio.h>

#define WRAPPER_MAGIC 0x43504C53u

int main(void) {
    int ok = 1;

    {
        vector<int, pool> row;
        row.push(1);
        row.push(2);

        map<int, vector<int, pool>, pool> mv;
        if (!mv.set(7, row)) ok = 0;
        vector<vector<int, pool>, pool> vv;
        if (vv.push(row) != 0) ok = 0;

        /* at()/get() must tag the clone they hand back. */
        {
            vector<int, pool> from_at = vv.at(0u);
            if (from_at.magic != WRAPPER_MAGIC) ok = 0;
        }
        {
            vector<int, pool> from_get = mv.get(7);
            if (from_get.magic != WRAPPER_MAGIC) ok = 0;
        }

        /* A tagged at() output passed to find() releases its old clone,
         * and the new clone replaces it. */
        {
            vector<int, pool> out = vv.at(0u);
            __cplus_stl_vector_int_pool_state *previous = out.data;
            if (previous == (__cplus_stl_vector_int_pool_state *)0) ok = 0;
            if (ok && !mv.find(7, &out)) ok = 0;
            if (ok && previous->released != 1) ok = 0;
            if (ok && out.data == previous) ok = 0;
            if (ok && out.magic != WRAPPER_MAGIC) ok = 0;
            if (ok && out.at(0u) != 1) ok = 0;
        }

        /* A failed clone must preserve the previous value and not release it. */
        {
            vector<int, pool> out = vv.at(0u);
            __cplus_stl_vector_int_pool_state *previous = out.data;
            cplus_ctl_inject_alloc_failure(1);
            int found = mv.find(7, &out);
            cplus_ctl_inject_alloc_failure(0);
            if (found != 0) ok = 0;
            if (out.data != previous) ok = 0;
            if (previous != (__cplus_stl_vector_int_pool_state *)0 &&
                previous->released != 0)
                ok = 0;
            if (out.magic != WRAPPER_MAGIC) ok = 0;
        }

        /* pop()/pop_front() return tagged owned clones with the right value. */
        {
            vector<vector<int, pool>, pool> pv;
            pv.push(row);
            pv.push(row);
            vector<int, pool> last = pv.pop();
            if (last.magic != WRAPPER_MAGIC || last.length() != 2u ||
                last.at(1u) != 2)
                ok = 0;
            vector<int, pool> first = pv.pop_front();
            if (first.magic != WRAPPER_MAGIC || first.length() != 2u ||
                first.at(0u) != 1)
                ok = 0;
        }

        vv.drop();
        mv.drop();
        row.drop();
    }

    if (!ok) {
        printf("ISSUE272_OUTPUT_TAG_FAIL\n");
        return 1;
    }
    printf("ISSUE272_OUTPUT_TAG_OK\n");
    return 0;
}
