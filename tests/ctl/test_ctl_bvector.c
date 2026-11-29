#include <assert.h>
#include <stdint.h>
#include <string.h>

#include <ctl/bvector.h>

int main(void) {
    bvec bits = bvec_init();
    assert(sizeof(bits) == sizeof(uint64_t *) + 2 * sizeof(size_t));
    assert(bvec_empty(&bits));
    for (size_t i = 0; i < 193; ++i)
        bvec_push_back(&bits, i % 3 == 0);
    assert(bvec_size(&bits) == 193);
    assert(bvec_capacity(&bits) >= 193);
    for (size_t i = 0; i < 193; ++i)
        assert(bvec_at(&bits, i) == (i % 3 == 0));
    bvec_set(&bits, 64, 1);
    bvec_set(&bits, 128, 0);
    assert(bvec_at(&bits, 64));
    assert(!bvec_at(&bits, 128));
    assert(bvec_at(&bits, 192));
    assert(!bvec_try_reserve(&bits, SIZE_MAX));
    assert(bvec_size(&bits) == 193);
    bvec_pop_back(&bits);
    assert(bvec_size(&bits) == 192);
    bvec_clear(&bits);
    assert(bvec_empty(&bits));
    bvec_free(&bits);
    assert(bits.words == NULL);
    assert(bits.size == 0 && bits.capacity == 0);
    return 0;
}
