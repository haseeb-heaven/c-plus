#ifndef CPLUS_EXAMPLES_CTL_DATASTACK_SHIM_H
#define CPLUS_EXAMPLES_CTL_DATASTACK_SHIM_H
#include <stddef.h>
#ifdef __cplusplus
extern "C" {
#endif
void *ctl_noheap_vec_create(void);
void ctl_noheap_vec_push(void *handle, int value);
size_t ctl_noheap_vec_size(void *handle);
int ctl_noheap_vec_at(void *handle, size_t index);
void ctl_noheap_vec_destroy(void *handle);
void *ctl_noheap_str_create(const char *seed);
void ctl_noheap_str_append(void *handle, const char *suffix);
size_t ctl_noheap_str_size(void *handle);
const char *ctl_noheap_str_c_str(void *handle);
void ctl_noheap_str_destroy(void *handle);
void *ctl_noheap_deq_create(void);
void ctl_noheap_deq_push(void *handle, int value);
void ctl_noheap_deq_pop_front(void *handle);
size_t ctl_noheap_deq_size(void *handle);
int ctl_noheap_deq_at(void *handle, size_t index);
void ctl_noheap_deq_destroy(void *handle);
void *ctl_noheap_map_create(void);
void ctl_noheap_map_put(void *handle, int key, int value);
size_t ctl_noheap_map_size(void *handle);
int ctl_noheap_map_get(void *handle, int key, int *out_value);
void ctl_noheap_map_destroy(void *handle);
#ifdef __cplusplus
}
#endif
#endif
