/* C ABI surface for the C+ adaptor-container extension.
 *
 * The four adaptors are implemented with the vendored CTL headers behind a
 * single opaque-handle C ABI.  All CTL storage is routed to the thread-local
 * DataStack by adaptor_shim.cp (compiled once in --legacy-c mode), so no C+
 * example performs a heap allocation or sees a raw CTL pointer.  The C layout
 * of every CTL container is untouched; only integer handles cross the ABI.
 */
#ifndef CPLUS_STL_ADAPTORS_ABI_H
#define CPLUS_STL_ADAPTORS_ABI_H

#include <stddef.h>
#ifdef __cplusplus
extern "C" {
#endif

/* Memory-policy tag.  Every policy is heap-free and backed by the DataStack.
 *   DATA_STACK: plain bump, reclaimed by the enclosing scope.
 *   SCOPE:      records the bump mark at create, rewinds it at destroy.
 *   ARENA:      chained DataStack blocks, grown on demand.
 *   STACK:      one fixed DataStack block; growth is refused when it fills.
 */
#define CPLUS_STL_POLICY_DATA_STACK 0
#define CPLUS_STL_POLICY_SCOPE 1
#define CPLUS_STL_POLICY_ARENA 2
#define CPLUS_STL_POLICY_STACK 3

void *stl_adaptor_stack_create(int policy, size_t capacity);
void *stl_adaptor_queue_create(int policy, size_t capacity);
void *stl_adaptor_pqueue_create(int policy, size_t capacity);
void *stl_adaptor_hive_create(int policy, size_t capacity);

int stl_adaptor_push(void *handle, int value);
int stl_adaptor_pop(void *handle, int *out);
int stl_adaptor_top(void *handle, int *out);
int stl_adaptor_front(void *handle, int *out);
int stl_adaptor_back(void *handle, int *out);
int stl_adaptor_at(void *handle, size_t index, int *out);
int stl_adaptor_empty(void *handle);
int stl_adaptor_is_full(void *handle);
size_t stl_adaptor_size(void *handle);
void stl_adaptor_clear(void *handle);
void stl_adaptor_destroy(void *handle);

int stl_adaptor_hive_insert(void *handle, int value);
int stl_adaptor_hive_erase(void *handle, int value);
int stl_adaptor_hive_contains(void *handle, int value);

#ifdef __cplusplus
}
#endif
#endif
