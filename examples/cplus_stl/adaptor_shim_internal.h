/* Internal contract shared by the two translation units of the adaptor shim.
 * Not part of the public C+ API.  Both units include the same CTL headers
 * with the same DataStack allocator macros, so no CTL call can reach the
 * process heap from either unit.
 */
#ifndef CPLUS_STL_ADAPTOR_SHIM_INTERNAL_H
#define CPLUS_STL_ADAPTOR_SHIM_INTERNAL_H

#include "cplus/cplus.h"
#include "stdlib/datastack.hp"
#include "stdlib/stl_adaptors_abi.h"
#include <stdlib.h>
#include <string.h>

#define ADAPT_PREFIX ((size_t)16)
#define ADAPT_BLOCK ((size_t)4096)

typedef struct adapt_ctx {
    int policy;
    stdlib_datastack *ds;
    unsigned char *block;
    size_t used;
    size_t cap;
    int exhausted; /* STACK policy refused its last block request */
} adapt_ctx;

typedef struct adaptor_handle {
    adapt_ctx ctx;
    stdlib_scratch_mark mark;
    void *container;
    int kind; /* 0 stack, 1 queue, 2 pqueue, 3 hive */
    int policy;
} adaptor_handle;

extern __thread stdlib_datastack stdlib_tls_datastack;
extern __thread adapt_ctx *adapt_active;

adapt_ctx *adapt_enter(adaptor_handle *handle);
void adapt_leave(adapt_ctx *previous);
void *adapt_take(size_t bytes);
void *adapt_malloc(size_t bytes);
void *adapt_calloc(size_t count, size_t size);
void *adapt_realloc(void *old_pointer, size_t bytes);

#define malloc adapt_malloc
#define calloc adapt_calloc
#define realloc adapt_realloc

#define POD
#define T int
#include <ctl/stack.h>
#define POD
#define T int
#include <ctl/queue.h>
#define POD
#define T int
#include <ctl/priority_queue.h>
#define POD
#define T int
#include <ctl/hive.h>

#undef realloc
#undef calloc
#undef malloc
#endif
