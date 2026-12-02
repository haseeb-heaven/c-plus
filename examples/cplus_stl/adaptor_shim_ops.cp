/* C ABI operations for the four adaptor containers.  Compiled with
 * --legacy-c alongside adaptor_shim.cp; CTL calls in this unit reach the
 * same DataStack allocator through adaptor_shim_internal.h.
 */
#include "cplus/cplus.h"
#include "stdlib/datastack.hp"
#include "stdlib/stl_adaptors_abi.h"
#include "adaptor_shim_internal.h"

int stl_adaptor_push(void *pointer, int value) {
    adaptor_handle *handle = (adaptor_handle *)pointer;
    size_t before;
    adapt_ctx *previous;
    if (handle == (adaptor_handle *)0 || handle->container == (void *)0)
        return -1;
    before = stl_adaptor_size(handle);
    previous = adapt_enter(handle);
    if (handle->kind == 0)
        stack_int_push((stack_int *)handle->container, value);
    else if (handle->kind == 1)
        queue_int_push((queue_int *)handle->container, value);
    else if (handle->kind == 2)
        pqu_int_push((pqu_int *)handle->container, value);
    else
        hive_int_insert((hive_int *)handle->container, value);
    adapt_leave(previous);
    return stl_adaptor_size(handle) > before ? 0 : -1;
}

int stl_adaptor_pop(void *pointer, int *out) {
    adaptor_handle *handle = (adaptor_handle *)pointer;
    adapt_ctx *previous;
    if (handle == (adaptor_handle *)0 || out == (int *)0 || stl_adaptor_empty(handle))
        return -1;
    previous = adapt_enter(handle);
    if (handle->kind == 0) {
        *out = *stack_int_top((stack_int *)handle->container);
        stack_int_pop((stack_int *)handle->container);
    } else if (handle->kind == 1) {
        *out = *queue_int_front((queue_int *)handle->container);
        queue_int_pop((queue_int *)handle->container);
    } else if (handle->kind == 2) {
        *out = *pqu_int_top((pqu_int *)handle->container);
        pqu_int_pop((pqu_int *)handle->container);
    } else {
        hive_int_it found = hive_int_begin((hive_int *)handle->container);
        *out = *hive_int_it_ref(&found);
        hive_int_erase_it(&found);
    }
    adapt_leave(previous);
    return 0;
}

int stl_adaptor_top(void *pointer, int *out) {
    adaptor_handle *handle = (adaptor_handle *)pointer;
    if (handle == (adaptor_handle *)0 || out == (int *)0 || stl_adaptor_empty(handle))
        return -1;
    if (handle->kind == 0)
        *out = *stack_int_top((stack_int *)handle->container);
    else if (handle->kind == 1)
        *out = *queue_int_front((queue_int *)handle->container);
    else if (handle->kind == 2)
        *out = *pqu_int_top((pqu_int *)handle->container);
    else {
        hive_int_it found = hive_int_begin((hive_int *)handle->container);
        *out = *hive_int_it_ref(&found);
    }
    return 0;
}

int stl_adaptor_front(void *pointer, int *out) {
    adaptor_handle *handle = (adaptor_handle *)pointer;
    if (handle == (adaptor_handle *)0 || out == (int *)0 || stl_adaptor_empty(handle))
        return -1;
    if (handle->kind == 1) {
        *out = *queue_int_front((queue_int *)handle->container);
        return 0;
    }
    return stl_adaptor_at(handle, 0, out);
}

int stl_adaptor_back(void *pointer, int *out) {
    adaptor_handle *handle = (adaptor_handle *)pointer;
    if (handle == (adaptor_handle *)0 || out == (int *)0 || stl_adaptor_empty(handle))
        return -1;
    if (handle->kind == 1) {
        *out = *queue_int_back((queue_int *)handle->container);
        return 0;
    }
    return stl_adaptor_at(handle, stl_adaptor_size(handle) - 1u, out);
}

static int adapt_less(int *left, int *right) {
    return *left < *right;
}

int stl_adaptor_at(void *pointer, size_t index, int *out) {
    adaptor_handle *handle = (adaptor_handle *)pointer;
    adapt_ctx *previous;
    int result = -1;
    if (handle == (adaptor_handle *)0 || out == (int *)0 || index >= stl_adaptor_size(handle))
        return -1;
    previous = adapt_enter(handle);
    if (handle->kind == 0) {
        *out = *stack_int___AT((stack_int *)handle->container, index);
        result = 0;
    } else if (handle->kind == 1) {
        *out = *queue_int___AT((queue_int *)handle->container, index);
        result = 0;
    } else if (handle->kind == 2) {
        /* A heap has no random access: drain into a scratch heap of the same
         * comparator, remember the requested rank, then restore the heap. */
        pqu_int *heap = (pqu_int *)handle->container;
        pqu_int scratch = pqu_int_init(adapt_less);
        size_t position = 0;
        int wanted = 0;
        while (!pqu_int_empty(heap)) {
            int item = *pqu_int_top(heap);
            pqu_int_pop(heap);
            pqu_int_push(&scratch, item);
            if (position == index)
                wanted = item;
            position++;
        }
        while (!pqu_int_empty(&scratch)) {
            int item = *pqu_int_top(&scratch);
            pqu_int_pop(&scratch);
            pqu_int_push(heap, item);
        }
        if (position > index) {
            *out = wanted;
            result = 0;
        }
    } else {
        hive_int_it found = hive_int_begin((hive_int *)handle->container);
        size_t position = 0;
        while (!hive_int_it_done(&found) && position < index) {
            hive_int_it_next(&found);
            position++;
        }
        if (!hive_int_it_done(&found)) {
            *out = *hive_int_it_ref(&found);
            result = 0;
        }
    }
    adapt_leave(previous);
    return result;
}

int stl_adaptor_empty(void *pointer) {
    adaptor_handle *handle = (adaptor_handle *)pointer;
    if (handle == (adaptor_handle *)0 || handle->container == (void *)0)
        return 1;
    if (handle->kind == 0)
        return stack_int_empty((stack_int *)handle->container);
    if (handle->kind == 1)
        return queue_int_empty((queue_int *)handle->container);
    if (handle->kind == 2)
        return pqu_int_empty((pqu_int *)handle->container);
    return hive_int_empty((hive_int *)handle->container);
}

size_t stl_adaptor_size(void *pointer) {
    adaptor_handle *handle = (adaptor_handle *)pointer;
    if (handle == (adaptor_handle *)0 || handle->container == (void *)0)
        return 0;
    if (handle->kind == 0)
        return stack_int_size((stack_int *)handle->container);
    if (handle->kind == 1)
        return queue_int_size((queue_int *)handle->container);
    if (handle->kind == 2)
        return pqu_int_size((pqu_int *)handle->container);
    return hive_int_size((hive_int *)handle->container);
}

int stl_adaptor_is_full(void *pointer) {
    adaptor_handle *handle = (adaptor_handle *)pointer;
    if (handle == (adaptor_handle *)0 || handle->policy != CPLUS_STL_POLICY_STACK)
        return 0;
    /* A fixed block never gives bytes back, so full stays set after the
     * first refused allocation until the container is dropped. */
    return handle->ctx.exhausted;
}

void stl_adaptor_clear(void *pointer) {
    adaptor_handle *handle = (adaptor_handle *)pointer;
    adapt_ctx *previous;
    int discarded = 0;
    if (handle == (adaptor_handle *)0 || handle->container == (void *)0)
        return;
    previous = adapt_enter(handle);
    if (handle->kind == 3)
        hive_int_clear((hive_int *)handle->container);
    else
        while (!stl_adaptor_empty(handle))
            stl_adaptor_pop(handle, &discarded);
    adapt_leave(previous);
}

void stl_adaptor_destroy(void *pointer) {
    adaptor_handle *handle = (adaptor_handle *)pointer;
    adapt_ctx *previous;
    if (handle == (adaptor_handle *)0)
        return;
    previous = adapt_enter(handle);
    if (handle->kind == 0)
        stack_int_free((stack_int *)handle->container);
    else if (handle->kind == 1)
        queue_int_free((queue_int *)handle->container);
    else if (handle->kind == 2)
        pqu_int_free((pqu_int *)handle->container);
    else
        hive_int_free((hive_int *)handle->container);
    adapt_leave(previous);
    if (handle->policy == CPLUS_STL_POLICY_SCOPE)
        stdlib_scratch_leave(handle->ctx.ds, handle->mark);
}

int stl_adaptor_hive_insert(void *pointer, int value) {
    return stl_adaptor_push(pointer, value);
}

int stl_adaptor_hive_erase(void *pointer, int value) {
    adaptor_handle *handle = (adaptor_handle *)pointer;
    adapt_ctx *previous;
    hive_int_it found;
    if (handle == (adaptor_handle *)0 || handle->kind != 3)
        return -1;
    previous = adapt_enter(handle);
    found = hive_int_find((hive_int *)handle->container, value);
    if (!hive_int_it_done(&found))
        hive_int_erase_it(&found);
    adapt_leave(previous);
    return hive_int_it_done(&found) ? -1 : 0;
}

int stl_adaptor_hive_contains(void *pointer, int value) {
    adaptor_handle *handle = (adaptor_handle *)pointer;
    if (handle == (adaptor_handle *)0 || handle->kind != 3)
        return 0;
    return hive_int_contains((hive_int *)handle->container, value);
}
