/* CTL inplace_vector: fixed-capacity storage, empty-container edges (#277),
 * and non-POD ownership across push/insert/erase/set/clear. */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    int *slot;
    int value;
} elem;

static int live_allocs = 0;

static elem elem_make(int value)
{
    elem e;
    e.slot = (int *)malloc(sizeof(int));
    assert(e.slot != NULL);
    *e.slot = value;
    e.value = value;
    live_allocs++;
    return e;
}

/* CTL non-POD hooks are named <T>_free / <T>_copy. */
static void elem_free(elem *e)
{
    if (e->slot != NULL) {
        free(e->slot);
        e->slot = NULL;
        live_allocs--;
    }
}

static elem elem_copy(elem *e)
{
    return elem_make(*e->slot);
}

#define T elem
#define N 8
#include <ctl/inplace_vector.h>

static int check_order(inplace_vec8_elem *v, const int *want, size_t n)
{
    size_t i;
    if (inplace_vec8_elem_size(v) != n)
        return 0;
    for (i = 0u; i < n; ++i) {
        elem *slot = inplace_vec8_elem_at(v, i);
        if (slot == NULL || slot->value != want[i])
            return 0;
    }
    return 1;
}

int main(void)
{
    inplace_vec8_elem v = inplace_vec8_elem_init();
    const int after_insert[] = {1, 9, 2, 3};
    const int after_erase[] = {1, 9, 3};
    const int after_set[] = {7, 9, 3};
    const int after_tail[] = {7, 9, 3, 5};
    inplace_vec8_elem_it it;

    /* Empty-container edges: no out-of-range read, iteration is finished. */
    assert(inplace_vec8_elem_front(&v) == NULL);
    assert(inplace_vec8_elem_back(&v) == NULL);
    it = inplace_vec8_elem_begin(&v);
    assert(inplace_vec8_elem_it_done(&it));
    it = inplace_vec8_elem_it_iter(&v, 5u);
    assert(inplace_vec8_elem_it_done(&it));
    it = inplace_vec8_elem_begin(&v);
    inplace_vec8_elem_it_advance(&it, 100);
    assert(inplace_vec8_elem_it_done(&it));

    /* Push three owned elements: ownership is transferred to the container. */
    inplace_vec8_elem_push_back(&v, elem_make(1));
    inplace_vec8_elem_push_back(&v, elem_make(2));
    inplace_vec8_elem_push_back(&v, elem_make(3));
    assert(live_allocs == 3);
    assert(check_order(&v, (const int[]){1, 2, 3}, 3u));

    /* Insert in the middle must move ownership, not duplicate it. */
    inplace_vec8_elem_insert_index(&v, 1u, elem_make(9));
    assert(live_allocs == 4);
    assert(check_order(&v, after_insert, 4u));

    /* Erase must release exactly the removed element. */
    inplace_vec8_elem_erase_index(&v, 2u);
    assert(live_allocs == 3);
    assert(check_order(&v, after_erase, 3u));

    /* set() must release the overwritten element. */
    inplace_vec8_elem_set(&v, 0u, elem_make(7));
    assert(live_allocs == 3);
    assert(check_order(&v, after_set, 3u));

    /* Appending at the end is a plain ownership transfer. */
    inplace_vec8_elem_insert_index(&v, inplace_vec8_elem_size(&v), elem_make(5));
    assert(live_allocs == 4);
    assert(check_order(&v, after_tail, 4u));

    /* Filling to capacity then inserting must free the rejected value. */
    while (inplace_vec8_elem_size(&v) < 8u)
        inplace_vec8_elem_push_back(&v, elem_make(11));
    assert(live_allocs == 8);
    inplace_vec8_elem_insert_index(&v, 0u, elem_make(99));
    assert(inplace_vec8_elem_size(&v) == 8u);
    assert(live_allocs == 8);

    inplace_vec8_elem_clear(&v);
    assert(live_allocs == 0);
    inplace_vec8_elem_free(&v);

    printf("ctl_inplace_vector: ok\n");
    return 0;
}
