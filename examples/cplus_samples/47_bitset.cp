// C+ fixed-width bitsets demo - issue #251.
// BitSet64 / BitSet128: inline uint64 words, no heap, no allocator.

#include "cplus/cplus.h"
#include "stdlib/advanced_bitset.hp"

int main(void) {
    println("ABI ", sizeof(BitSet64), " ", sizeof(BitSet128),
            " ", __alignof__(BitSet64), " ", __alignof__(BitSet128));

    BitSet64 empty_bitset64 = BitSet64();
    println("INITIAL64 ", empty_bitset64.count(), " ", empty_bitset64.any(),
            " ", empty_bitset64.all(), " ", empty_bitset64.none());

    empty_bitset64.set(0);
    empty_bitset64.set(7);
    empty_bitset64.set(63);
    println("SET64 ", empty_bitset64.test(0), " ", empty_bitset64.test(7),
            " ", empty_bitset64.test(63), " ", empty_bitset64.test(8),
            " ", empty_bitset64.count(), " ", empty_bitset64.any(),
            " ", empty_bitset64.none());

    empty_bitset64.clear(7);
    println("CLEAR64 ", empty_bitset64.test(7), " ", empty_bitset64.count());

    empty_bitset64.toggle(8);
    empty_bitset64.toggle(63);
    println("TOGGLE64 ", empty_bitset64.test(8), " ", empty_bitset64.test(63),
            " ", empty_bitset64.count());

    println("BOUNDS64 ", empty_bitset64.set(64), " ", empty_bitset64.test(64),
            " ", empty_bitset64.clear(64), " ", empty_bitset64.toggle(64),
            " ", empty_bitset64.test(64), " ", empty_bitset64.count());

    for (unsigned bit_index = 0; bit_index < 64; bit_index++) {
        empty_bitset64.set(bit_index);
    }
    println("FULL64 ", empty_bitset64.count(), " ", empty_bitset64.all(),
            " ", empty_bitset64.any(), " ", empty_bitset64.none());

    BitSet128 empty_bitset128 = BitSet128();
    println("INITIAL128 ", empty_bitset128.count(), " ", empty_bitset128.any(),
            " ", empty_bitset128.all(), " ", empty_bitset128.none());

    empty_bitset128.set(0);
    empty_bitset128.set(63);
    empty_bitset128.set(64);
    empty_bitset128.set(127);
    println("SET128 ", empty_bitset128.test(0), " ", empty_bitset128.test(63),
            " ", empty_bitset128.test(64), " ", empty_bitset128.test(127),
            " ", empty_bitset128.count(), " ", empty_bitset128.any(),
            " ", empty_bitset128.none());

    empty_bitset128.clear(63);
    empty_bitset128.toggle(64);
    empty_bitset128.toggle(100);
    println("MUTATE128 ", empty_bitset128.test(63), " ", empty_bitset128.test(64),
            " ", empty_bitset128.test(100), " ", empty_bitset128.count());

    println("BOUNDS128 ", empty_bitset128.set(128), " ", empty_bitset128.test(128),
            " ", empty_bitset128.clear(128), " ", empty_bitset128.toggle(128),
            " ", empty_bitset128.test(128), " ", empty_bitset128.count());

    for (unsigned bit_index = 0; bit_index < 128; bit_index++) {
        empty_bitset128.set(bit_index);
    }
    println("FULL128 ", empty_bitset128.count(), " ", empty_bitset128.all(),
            " ", empty_bitset128.any(), " ", empty_bitset128.none());

    for (unsigned bit_index = 0; bit_index < 128; bit_index++) {
        empty_bitset128.clear(bit_index);
    }
    println("CLEARED128 ", empty_bitset128.count(), " ", empty_bitset128.any(),
            " ", empty_bitset128.all(), " ", empty_bitset128.none());

    return 0;
}
