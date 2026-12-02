/* Thin C ABI shim for the vendored CTL containers.
 *
 * Compiled once with --legacy-c.  All CTL storage is routed through the
 * thread-local DataStack: malloc/calloc/realloc map to stdlib_datastack_alloc
 * and free is a no-op reclaimed by a single scope rewind.  No C+ example sees
 * a raw allocator call or a raw CTL pointer.
 */
#include "cplus/cplus.h"
#include "stdlib/datastack.hp"
#include "stdlib/scoped_mem.hp"
#include <stdlib.h>
#include <string.h>

__thread stdlib_datastack stdlib_tls_datastack;

typedef struct ctl_ds_header {
    size_t requested;
} ctl_ds_header;

#define CTL_DS_PREFIX ((size_t)16)

static stdlib_datastack *ctl_ds_stack(void) {
    error allocation_error = error();
    return stdlib_thread_datastack(&allocation_error);
}

static void *ctl_ds_take(size_t bytes) {
    error allocation_error = error();
    ctl_ds_header header;
    void *raw =
        stdlib_datastack_alloc(ctl_ds_stack(), bytes + CTL_DS_PREFIX, 16u, &allocation_error);
    if (raw == (void *)0)
        return (void *)0;
    header.requested = bytes;
    memcpy(raw, &header, sizeof(header));
    return (void *)((unsigned char *)raw + CTL_DS_PREFIX);
}

static void *ctl_ds_malloc(size_t bytes) {
    return ctl_ds_take(bytes);
}

static void *ctl_ds_calloc(size_t count, size_t size) {
    if (size != 0 && count > (size_t)-1 / size)
        return (void *)0;
    return ctl_ds_take(count * size);
}

static void *ctl_ds_realloc(void *old_pointer, size_t bytes) {
    ctl_ds_header header;
    void *fresh;
    size_t copy_bytes;
    if (old_pointer == (void *)0)
        return ctl_ds_take(bytes);
    memcpy(&header, (const unsigned char *)old_pointer - CTL_DS_PREFIX, sizeof(header));
    fresh = ctl_ds_take(bytes);
    if (fresh == (void *)0)
        return (void *)0;
    copy_bytes = header.requested < bytes ? header.requested : bytes;
    memcpy(fresh, old_pointer, copy_bytes);
    return fresh;
}

/* CTL frees bump blocks one by one; a no-op keeps every byte alive until the
 * enclosing DataStack scope rewinds it in one store. */
void free(void *pointer) {
    (void)pointer;
}

static void ctl_ds_free(void *pointer) {
    (void)pointer;
}

/* Route every CTL header allocation call to the DataStack. */
#define malloc ctl_ds_malloc
#define calloc ctl_ds_calloc
#define realloc ctl_ds_realloc

#define POD
#define T int
#include <ctl/vector.h>
#define POD
#define T int
#include <ctl/deque.h>

typedef struct KeyValue {
    int key;
    int value;
} KeyValue;

static int key_value_compare(KeyValue *left, KeyValue *right) {
    return (left->key > right->key) - (left->key < right->key);
}

#define POD
#define NOT_INTEGRAL
#define T KeyValue
#include <ctl/map.h>

#include <ctl/string.h>
#undef CTL_STR
#undef POD
#undef T

#undef realloc
#undef calloc
#undef malloc

void *ctl_noheap_vec_create(void) {
    vec_int *container = (vec_int *)ctl_ds_take(sizeof(vec_int));
    if (container == (vec_int *)0)
        return (void *)0;
    *container = vec_int_init();
    return (void *)container;
}

void ctl_noheap_vec_push(void *handle, int incoming_value) {
    vec_int_push_back((vec_int *)handle, incoming_value);
}

size_t ctl_noheap_vec_size(void *handle) {
    return vec_int_size((vec_int *)handle);
}

int ctl_noheap_vec_at(void *handle, size_t index) {
    return *vec_int_at((vec_int *)handle, index);
}

void ctl_noheap_vec_destroy(void *handle) {
    ctl_ds_free(handle);
}

void *ctl_noheap_str_create(const char *seed) {
    str *container = (str *)ctl_ds_take(sizeof(str));
    if (container == (str *)0)
        return (void *)0;
    *container = str_init(seed);
    return (void *)container;
}

void ctl_noheap_str_append(void *handle, const char *suffix) {
    str_append((str *)handle, suffix);
}

size_t ctl_noheap_str_size(void *handle) {
    return str_size((str *)handle);
}

const char *ctl_noheap_str_c_str(void *handle) {
    return str_c_str((str *)handle);
}

void ctl_noheap_str_destroy(void *handle) {
    ctl_ds_free(handle);
}

void *ctl_noheap_deq_create(void) {
    deq_int *container = (deq_int *)ctl_ds_take(sizeof(deq_int));
    if (container == (deq_int *)0)
        return (void *)0;
    *container = deq_int_init();
    return (void *)container;
}

void ctl_noheap_deq_push(void *handle, int incoming_value) {
    deq_int_push_back((deq_int *)handle, incoming_value);
}

void ctl_noheap_deq_pop_front(void *handle) {
    deq_int_pop_front((deq_int *)handle);
}

size_t ctl_noheap_deq_size(void *handle) {
    return deq_int_size((deq_int *)handle);
}

int ctl_noheap_deq_at(void *handle, size_t index) {
    return *deq_int_at((deq_int *)handle, index);
}

void ctl_noheap_deq_destroy(void *handle) {
    ctl_ds_free(handle);
}

void *ctl_noheap_map_create(void) {
    map_KeyValue *container = (map_KeyValue *)ctl_ds_take(sizeof(map_KeyValue));
    if (container == (map_KeyValue *)0)
        return (void *)0;
    *container = map_KeyValue_init(key_value_compare);
    return (void *)container;
}

void ctl_noheap_map_put(void *handle, int key, int value) {
    KeyValue row;
    row.key = key;
    row.value = value;
    map_KeyValue_insert((map_KeyValue *)handle, row);
}

size_t ctl_noheap_map_size(void *handle) {
    return map_KeyValue_size((map_KeyValue *)handle);
}

int ctl_noheap_map_get(void *handle, int key, int *out_value) {
    KeyValue probe;
    map_KeyValue_it found;
    probe.key = key;
    probe.value = 0;
    found = map_KeyValue_find((map_KeyValue *)handle, probe);
    if (map_KeyValue_it_done(&found))
        return -1;
    *out_value = found.ref->value;
    return 0;
}

void ctl_noheap_map_destroy(void *handle) {
    ctl_ds_free(handle);
}
