/* Packed boolean vector. SPDX-License-Identifier: MIT */
#include <ctl/ctl.h>
#if defined(B)
#define A B
#else
#ifndef CTL_BVECTOR_H
#define CTL_BVECTOR_H
#define A bvec
#endif
#endif
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <assert.h>
typedef struct A { uint64_t *words; size_t size, capacity; } A;
static inline A JOIN(A, init)(void) { return (A){0}; }
static inline int JOIN(A, empty)(const A *self) { return self->size == 0; }
static inline size_t JOIN(A, size)(const A *self) { return self->size; }
static inline size_t JOIN(A, capacity)(const A *self) { return self->capacity; }
static inline bool JOIN(A, at)(const A *self, size_t index) { assert(index < self->size); return (self->words[index >> 6] >> (index & 63)) & 1u; }
static inline bool JOIN(A, try_reserve)(A *self, size_t capacity) {
    if (capacity <= self->capacity) return true;
    if (capacity > SIZE_MAX - 63u) return false;
    size_t words = (capacity + 63u) >> 6;
    if (words > SIZE_MAX / sizeof(*self->words)) return false;
    uint64_t *p = (uint64_t *)CTL_REALLOC(self->words, words * sizeof(*p));
    if (!p) return false;
    for (size_t i = (self->capacity + 63u) >> 6; i < words; i++) p[i] = 0;
    self->words = p;
    self->capacity = words << 6;
    return true;
}
static inline void JOIN(A, reserve)(A *self, size_t capacity) { bool reserved = JOIN(A, try_reserve)(self, capacity); assert(reserved); (void)reserved; }
static inline void JOIN(A, set)(A *self, size_t index, bool value) { assert(index < self->size); uint64_t bit = UINT64_C(1) << (index & 63); if (value) self->words[index >> 6] |= bit; else self->words[index >> 6] &= ~bit; }
static inline void JOIN(A, push_back)(A *self, bool value) { if (self->size == self->capacity) JOIN(A, reserve)(self, self->capacity ? self->capacity * 2 : 64); size_t index = self->size++; if (value) self->words[index >> 6] |= UINT64_C(1) << (index & 63); else self->words[index >> 6] &= ~(UINT64_C(1) << (index & 63)); }
static inline void JOIN(A, pop_back)(A *self) { assert(self->size); self->size--; self->words[self->size >> 6] &= ~(UINT64_C(1) << (self->size & 63)); }
static inline void JOIN(A, clear)(A *self) { self->size = 0; }
static inline void JOIN(A, free)(A *self) { CTL_FREE(self->words); *self = JOIN(A, init)(); }
#undef A
