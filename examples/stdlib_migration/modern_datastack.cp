/* Issue #250 part F: MODERN C+ library family boundary.
 *
 * Demonstrates, with existing stdlib header APIs only, the four contracts that
 * define the boundary: a scoped data stack with one-store release, a scoped
 * arena whose tracked takes block a rewind until released, pooled slot
 * allocations with generation-checked stable handles, and error/RAII drop.
 * No new keyword, no new header API and no C ABI change is introduced here.
 *
 * Output is deterministic: one verdict per case plus a final OK/FAIL line.
 */
#include "cplus/cplus.h"
#include "stdlib/error.hp"
#include "stdlib/datastack.hp"
#include "stdlib/arena.hp"
#include "stdlib/mempool.hp"
#include "stdlib/cplus_stack.hp"

struct migration_item {
    int id;
    int hp;
};

static int failures = 0;

static void verdict(const char *label, int ok) {
    if (ok) {
        println("MODERN_DS", label, "yes");
    } else {
        println("MODERN_DS", label, "no");
        failures++;
    }
}

int main(void) {
    error e = error();
    goose_stack *ds = goose_stack_current(&e);
    size_t start, middle;
    unsigned char *p, *q;

    /* Intentional refusals are recorded in `error`; keep stderr deterministic. */
    stdlib_set_error_callback((stdlib_error_callback)0);
    if (ds == (goose_stack *)0 || ds->base == (unsigned char *)0) {
        println("MODERN_DS", "thread_stack", "no");
        return 1;
    }
    verdict("thread_stack", e.ok() == 1);
    start = (size_t)(ds->top - ds->base);

    /* ---- One-store release, nested RAII scopes ------------------------ */
    {
        goose_scope outer = goose_scope(ds);
        unsigned char *keep = (unsigned char *)goose_alloc(ds, 16u, &e);
        verdict("scratch_bump", keep != (unsigned char *)0 && keep[0] == 0);
        middle = (size_t)(ds->top - ds->base);
        {
            goose_scope inner = goose_scope(ds);
            p = (unsigned char *)goose_alloc(ds, 64u, &e);
            q = (unsigned char *)goose_alloc(ds, 32u, &e);
            verdict("bump_aligned_zeroed",
                    p != (unsigned char *)0 && q != (unsigned char *)0 &&
                    q > p && (((unsigned long)p) & 15ul) == 0ul &&
                    p[0] == 0 && p[63] == 0 && q[31] == 0);
            verdict("bump_advanced",
                    (size_t)(ds->top - ds->base) >= middle + 96u);
            inner.drop(); /* one store restores top to the inner mark */
            verdict("one_store_release",
                    (size_t)(ds->top - ds->base) == middle);
        }
        outer.drop();
        verdict("nested_release", (size_t)(ds->top - ds->base) == start);
    }

    /* ---- Recoverable error surface ------------------------------------ */
    error_reset(&e);
    p = (unsigned char *)stdlib_datastack_alloc(ds, 0u, 16u, &e);
    verdict("error_refusal",
            p == (unsigned char *)0 && e.ok() == 0 &&
            e.failed_now() == 1 &&
            e.category() == STDLIB_CATEGORY_INVALID);
    e.clear();
    verdict("error_clear",
            e.ok() == 1 && e.code() == 0 &&
            e.category() == STDLIB_CATEGORY_OK);

    /* ---- Scoped arena: tracked takes, RAII drop ------------------------ */
    {
        stdlib_arena a;
        if (goose_arena_open(&a, 96u, &e) != STDLIB_OK) {
            verdict("arena_open", 0);
        } else {
            stdlib_arena_scope scope = stdlib_arena_scope(&a);
            unsigned char *x = (unsigned char *)scope.take(32u, 16u, &e);
            unsigned char *y = (unsigned char *)scope.take(48u, 16u, &e);
            verdict("arena_scoped_take",
                    x != (unsigned char *)0 && y != (unsigned char *)0 &&
                    x != y && stdlib_arena_used(&a) > 0u);
            scope.drop(); /* retires both tokens, then rewinds the arena */
            verdict("arena_raii_drop", stdlib_arena_used(&a) == 0u);
            stdlib_arena_destroy(&a, &e);
        }
    }

    /* ---- Tracked allocation: rewind refuses a live pointer ------------ */
    {
        stdlib_arena a;
        unsigned long long token = 0ull;
        unsigned char *tracked;
        if (stdlib_arena_init(&a, 64u, &e) != STDLIB_OK) {
            verdict("tracked_arena_open", 0);
        } else {
            tracked = (unsigned char *)stdlib_arena_take_checked(
                &a, 16u, 16u, &token, &e);
            verdict("tracked_take",
                    tracked != (unsigned char *)0 && token != 0ull);
            verdict("rewind_refused",
                    stdlib_arena_rewind_checked(&a, &e) == STDLIB_FAIL &&
                    e.category() == STDLIB_CATEGORY_LIFECYCLE);
            verdict("tracked_release",
                    stdlib_arena_release_checked(&a, tracked, token, &e) ==
                    STDLIB_OK);
            verdict("rewind_after_release",
                    stdlib_arena_rewind_checked(&a, &e) == STDLIB_OK);
            stdlib_arena_destroy(&a, &e);
        }
    }

    /* ---- Pooled allocations: stable handles, refusal, RAII destroy ----
     * A handle is resolved at slot 0: slot_ref_get() calls cplus_check_live(),
     * which recognises the allocation base but not interior slot addresses.
     * Growth still happens (the second take crosses the initial capacity),
     * and the handle is re-resolved after the backing array moves. */
    {
        goose_pool pool;
        goose_ref r1, r2, r3, stale;
        struct migration_item *i1;
        if (goose_pool_open(&pool, sizeof(struct migration_item), 2u, &e) !=
            STDLIB_OK) {
            verdict("pool_open", 0);
        } else {
            stdlib_slot_pool_scope guard = stdlib_slot_pool_scope(&pool);
            if (goose_pool_take(&pool, &r1, &e) == STDLIB_OK) {
                i1 = (struct migration_item *)goose_ref_get(&r1, &e);
                if (i1 != (struct migration_item *)0) {
                    i1->id = 11; i1->hp = 7;
                    /* Third take grows the backing array: the handle survives. */
                    if (goose_pool_take(&pool, &r2, &e) == STDLIB_OK &&
                        goose_pool_take(&pool, &r3, &e) == STDLIB_OK) {
                        i1 = (struct migration_item *)goose_ref_get(&r1, &e);
                        verdict("pool_growth_stable_handle",
                                i1 != (struct migration_item *)0 &&
                                i1->id == 11 && i1->hp == 7 &&
                                pool.capacity >= 3u);
                        goose_ref_release(&r3, &e);
                        goose_ref_release(&r2, &e);
                    } else {
                        verdict("pool_growth_stable_handle", 0);
                    }
                } else {
                    verdict("pool_growth_stable_handle", 0);
                }
                stale = r1;
                goose_ref_release(&r1, &e);
                verdict("stale_ref_refused",
                        goose_ref_get(&stale, &e) == (void *)0 &&
                        e.category() == STDLIB_CATEGORY_LIFECYCLE);
                stdlib_slot_ref_free(&stale, &e); /* double free refused */
                verdict("double_free_refused",
                        e.category() == STDLIB_CATEGORY_OWNERSHIP);
            } else {
                verdict("pool_growth_stable_handle", 0);
                verdict("stale_ref_refused", 0);
                verdict("double_free_refused", 0);
            }
            guard.drop(); /* destroys the pool backing storage */
        }
    }

    if (failures == 0) {
        println("MODERN_DS_OK");
        return 0;
    }
    println("MODERN_DS_FAIL", failures);
    return 1;
}
