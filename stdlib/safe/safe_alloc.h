#ifndef CPLUS_SAFE_ALLOC_H
#define CPLUS_SAFE_ALLOC_H
#include <stddef.h>
#include <stdint.h>
#include "safe_error.h"
#if defined(__cplusplus)
extern "C" {
#endif
#ifndef RSIZE_MAX_MEM
#define RSIZE_MAX_MEM ((size_t)(SIZE_MAX >> 1))
#endif
/* Additive internal hardening marker: the recent-free cache is open-addressed
 * and generation-tagged, so colliding freed addresses no longer evict one
 * another and a real double free is classified as such even after a bucket
 * collision.  The layout of cplus_safe_alloc_meta is unchanged. */
#define CPLUS_SAFE_HAS_TAGGED_RECENT_CACHE 1
/* Optional C+ extension with standard C allocator signatures and a
 * thread-safe live-allocation metadata table.
 *
 * Ownership model
 * ---------------
 * Every block returned by malloc_s/calloc_s/realloc_s/aligned_alloc_s is
 * recorded in a thread-safe live-allocation table (pointer, byte_size,
 * elem_size, generation).  The table is what makes the following detections
 * possible *for blocks that came from this allocator*:
 *   - double free      (pointer was released earlier; bounded recent-free cache)
 *   - invalid free     (pointer is not a live block of this allocator: stack,
 *                       static, interior pointer, or raw malloc() memory)
 *   - leak counting    (cplus_safe_alloc_live_count/bytes)
 *   - length queries   (cplus_safe_ptr_size, cplus_safe_ptr_elem_size,
 *                       cplus_safe_ptr_count, cplus_safe_query_length,
 *                       cplus_safe_alloc_get_meta)
 *   - stale metadata   (generation check detects freed or re-issued addresses)
 * Blocks from raw malloc() must be released with raw free(); passing them to
 * free_s/realloc_s is refused (the block is left alone: a leak is safer than
 * corrupting the heap) and sets errno = EINVAL.
 *
 * Limits (honest): the recent-free cache is bounded (1024 entries,
 * open-addressed with linear probing and a recorded generation), so a double
 * free of a very old block whose address has not been reused is still reported
 * as an *invalid* free (never freed twice).  Colliding freed addresses no
 * longer evict one another.  A stale alias of a block whose address was
 * re-issued is indistinguishable from the new owner to the legacy free APIs;
 * use free_checked_generation_s / cplus_safe_transfer_ownership_generation to
 * reject it explicitly.  This is runtime diagnosis, not a proof of lifetime
 * safety.
 *
 * Contracts (standard C parameter lists and return types):
 *   malloc_s(size): returns NULL (errno=EINVAL if size > RSIZE_MAX_MEM,
 *     errno=ENOMEM on OOM); size 0 yields a defined 1-byte tracked block.
 *   calloc_s(count, size): returns NULL with errno=EOVERFLOW on count*size
 *     overflow (> RSIZE_MAX_MEM); zero count/size yields a defined 1-byte
 *     zeroed block; records elem_size.
 *   realloc_s(ptr, size): ptr==NULL acts like malloc_s(size); on invalid ptr or
 *     size > RSIZE_MAX_MEM or OOM returns NULL (errno=EINVAL/ENOMEM) and leaves
 *     ptr live and untouched; on success preserves elem_size & bumps generation.
 *   free_s(ptr): NULL is a no-op; rejects double/invalid free safely.
 *   aligned_alloc_s(alignment, size): requires power-of-two >= sizeof(void*).
 */
void *malloc_s(size_t size);
void *calloc_s(size_t count, size_t size);
void *realloc_s(void *ptr, size_t size);
void free_s(void *ptr);

/* Checked extension returning CPLUS_SAFE_OK (0) for NULL or a valid live block,
 * or CPLUS_SAFE_EINVAL for a double free or unowned/invalid pointer (refused). */
int free_checked_s(void *ptr);

/* Additive generation-aware hardening (no change to the symbols above).
 * Define CPLUS_SAFE_HAS_GENERATION_HELPERS when these are available.
 *
 * free_checked_generation_s releases `ptr` only when it is a live block whose
 * generation equals `generation` (captured earlier via cplus_safe_alloc_get_meta).
 * A stale alias at a reissued address, a double free, or an unowned pointer is
 * refused with CPLUS_SAFE_EINVAL / errno=EINVAL and leaves the live table and
 * the block untouched. generation == 0 and NULL are refused.
 *
 * cplus_safe_transfer_ownership_generation is the same as
 * cplus_safe_transfer_ownership but additionally refuses when the source
 * generation no longer matches; both out-params are untouched on refusal. */
#define CPLUS_SAFE_HAS_GENERATION_HELPERS 1
int free_checked_generation_s(void *ptr, unsigned long long generation);
int cplus_safe_transfer_ownership_generation(void **dst, void **src,
                                            unsigned long long generation);

/* Aligned allocation returning NULL on invalid alignment or OOM. */
void *aligned_alloc_s(size_t alignment, size_t size);

/* Allocation metadata and safe length-query API (thread-safe).
 *
 * Internal implementation symbols.  They stay exported for ABI
 * compatibility, but new code should use the `_s` wrappers below; the
 * `cplus_` spelling is not the public API. */
typedef struct cplus_safe_alloc_meta {
    size_t byte_size;
    size_t elem_size;
    size_t elem_count;
    unsigned long long generation;
    int is_live;
} cplus_safe_alloc_meta;

int    cplus_safe_alloc_get_meta(const void *ptr, cplus_safe_alloc_meta *out);
int    cplus_safe_ptr_is_live(const void *ptr);
int    cplus_safe_ptr_was_freed(const void *ptr);
size_t cplus_safe_ptr_size(const void *ptr);       /* 0 when not a live block */
size_t cplus_safe_ptr_remaining(const void *ptr);  /* bytes from an interior pointer to the block end */
/* Remaining writable bytes from `ptr` to the end of its containing live
 * block. Works for INTERIOR pointers (base + offset), which is what ordinary
 * `memset(buffer + offset, ...)` / `memcpy` calls actually pass. Returns 0
 * (size_t)-1 when the pointer is not inside any tracked live block; 0 for
 * the one-past-the-end address of a tracked block. */
size_t cplus_safe_remaining_capacity(const void *ptr);
size_t cplus_safe_ptr_elem_size(const void *ptr);  /* 0 when not a live block */
size_t cplus_safe_ptr_count(const void *ptr);      /* byte_size / elem_size */
int    cplus_safe_query_length(const void *ptr, size_t elem_size, size_t *out_count);
int    cplus_safe_ptr_check_generation(const void *ptr, unsigned long long generation);
size_t cplus_safe_alloc_live_count(void);
size_t cplus_safe_alloc_live_bytes(void);
#define cplus_safe_len(ptr) \
    ((ptr) != NULL ? (cplus_safe_ptr_size(ptr) / sizeof(*(ptr))) : (size_t)0)

/* Explicit ownership transfer: *dst takes the block, *src becomes NULL, and
 * the block's generation is bumped.  EINVAL if either address is NULL, *src
 * is not a live allocation, or *dst already holds a pointer. */
int cplus_safe_transfer_ownership(void **dst, void **src);

/* Allocation-failure injection (testing aid; OFF by default).
 * After `fail_after(n)`, the next n allocations succeed and every later
 * allocation through this API fails with ENOMEM until `fail_reset()`. */
void cplus_safe_alloc_fail_after(long count);
void cplus_safe_alloc_fail_reset(void);
unsigned long cplus_safe_alloc_seq(void);

/* Public Safe-C (`_s`) query surface.  These wrap the internal symbols so
 * callers never need the `cplus_` spelling. */
typedef cplus_safe_alloc_meta alloc_meta_s;

static inline int alloc_get_meta_s(const void *ptr, alloc_meta_s *out) {
    return cplus_safe_alloc_get_meta(ptr, out);
}
static inline int ptr_is_live_s(const void *ptr) {
    return cplus_safe_ptr_is_live(ptr);
}
static inline int ptr_was_freed_s(const void *ptr) {
    return cplus_safe_ptr_was_freed(ptr);
}
static inline size_t ptr_size_s(const void *ptr) {
    return cplus_safe_ptr_size(ptr);
}
static inline size_t ptr_remaining_s(const void *ptr) {
    return cplus_safe_ptr_remaining(ptr);
}
static inline size_t remaining_capacity_s(const void *ptr) {
    return cplus_safe_remaining_capacity(ptr);
}
static inline size_t ptr_elem_size_s(const void *ptr) {
    return cplus_safe_ptr_elem_size(ptr);
}
static inline size_t ptr_count_s(const void *ptr) {
    return cplus_safe_ptr_count(ptr);
}
static inline int query_length_s(const void *ptr, size_t elem_size,
                                 size_t *out_count) {
    return cplus_safe_query_length(ptr, elem_size, out_count);
}
static inline int ptr_check_generation_s(const void *ptr,
                                         unsigned long long generation) {
    return cplus_safe_ptr_check_generation(ptr, generation);
}
static inline size_t alloc_live_count_s(void) {
    return cplus_safe_alloc_live_count();
}
static inline size_t alloc_live_bytes_s(void) {
    return cplus_safe_alloc_live_bytes();
}
static inline int transfer_ownership_s(void **dst, void **src) {
    return cplus_safe_transfer_ownership(dst, src);
}
static inline int transfer_ownership_generation_s(
    void **dst, void **src, unsigned long long generation) {
    return cplus_safe_transfer_ownership_generation(dst, src, generation);
}
static inline void alloc_fail_after_s(long count) {
    cplus_safe_alloc_fail_after(count);
}
static inline void alloc_fail_reset_s(void) {
    cplus_safe_alloc_fail_reset();
}
static inline unsigned long alloc_seq_s(void) {
    return cplus_safe_alloc_seq();
}
#define len_s(ptr) cplus_safe_len(ptr)
#if defined(__cplusplus)
}
#endif
#endif
