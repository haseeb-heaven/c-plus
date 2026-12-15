/* C+ memory policies: the same CRUD operations on four vector policies.
 *
 *   vector<int>              default   - managed heap
 *   vector<int, arena>       arena     - bump / region allocator
 *   vector<int, pool>        pool      - fixed-size free list
 *   vector<int, datastack>   datastack - LIFO scratch stack
 *
 * CRUD = Create (push), Read (index/size/at), Update ([]=), Delete
 *        (pop/erase/clear).  One main, easy to compare line by line.
 *
 * One-page comparison of the policies: MEMORY_POLICIES.md (same folder).
 *
 * Build & run (from repo root):
 *   ./build/c+ examples/cplus_stl/memory_allocators_crud.cp --default \
 *       --sanitize=none -I. -o /tmp/memory_crud && /tmp/memory_crud
 */
#include "cplus/cplus.h"
#include "stdlib/io.hp"
#include "stdlib/ctl/vector.hp"

int main(void) {
    try {
        println("== default (managed heap) ==");
        vector<int> heap = {1, 2, 3};
        heap.push_back(4);                              /* Create */
        println("create {}", heap);
        println("read   [0]={} at(2)={} len={}", heap[0], heap.at(2),
                heap.length());
        heap[1] = 20;                                   /* Update */
        println("update {}", heap);
        println("delete pop={} erase(0)={}", heap.pop(), heap.erase(0));
        println("after  {}", heap);
        println("len={}", heap.length());
        heap.clear();

        println("");
        println("== arena (bump / region) ==");
        vector<int, arena> arena_v = {10, 20, 30, 40};
        arena_v.push_back(50);                          /* Create */
        println("create {}", arena_v);
        println("read   [2]={} len={}", arena_v[2], arena_v.length());
        arena_v[0] = 11;                                /* Update */
        println("update {}", arena_v);
        println("delete pop={}", arena_v.pop());
        println("after  {}", arena_v);
        println("len={}", arena_v.length());
        arena_v.clear();

        println("");
        println("== pool (fixed-size free list) ==");
        vector<int, pool> pool_v;
        pool_v.push(7);                                 /* Create */
        pool_v.push(8);
        pool_v.push(9);
        println("create {}", pool_v);
        println("read   [1]={} size={}", pool_v[1], pool_v.size());
        pool_v[1] = 80;                                 /* Update */
        println("update {}", pool_v);
        println("delete pop={}", pool_v.pop());
        println("after  {}", pool_v);
        println("size={}", pool_v.size());
        pool_v.clear();

        println("");
        println("== datastack (LIFO scratch) ==");
        vector<int, datastack> stack_v = {5, 6, 7};
        stack_v.push(8);                                /* Create */
        println("create {}", stack_v);
        println("read   [0]={} contains(7)={} len={}", stack_v[0],
                stack_v.contains(7), stack_v.length());
        stack_v[2] = 70;                                /* Update */
        println("update {}", stack_v);
        println("delete remove(5)={}", stack_v.remove(5));
        println("after  {}", stack_v);
        println("len={}", stack_v.length());
        stack_v.clear();
    } catch (Exception err) {
        println("Caught exception (code {}): {}", err.code, err.message);
    }

    println("");
    println("MEMORY_CRUD_OK");
    return 0;
}
