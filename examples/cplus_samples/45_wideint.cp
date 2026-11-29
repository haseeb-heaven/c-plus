// C+ wide integer demo - issue #251.
// Inline 256-bit signed and unsigned values: no heap, no allocator, no
// pointer members; every operation is fixed-size and deterministic.

#include "cplus/cplus.h"
#include "stdlib/advanced_wideint.hp"

/* Build 2^exponent by repeated doubling from one. */
static uint256 uint256_power_of_two(unsigned exponent) {
    uint256 result = uint256_from_u64(1ull);
    unsigned step;
    for (step = 0; step < exponent; step++) {
        result = result.add(result);
    }
    return result;
}

int main(void) {
    char decimal_buffer[CPLUS_WIDEINT_DECIMAL_CAPACITY];
    int written;

    uint256 unsigned_zero = uint256_zero();
    int256 signed_zero = int256_zero();
    println("ZERO ", unsigned_zero.bit_length(), " ", signed_zero.bit_length(),
            " ", unsigned_zero.equal(uint256_from_u64(0ull)));

    uint256 unsigned_seed = uint256_from_u64(18446744073709551615ull);
    written = unsigned_seed.to_decimal(decimal_buffer, sizeof(decimal_buffer));
    println("FROM_U64 ", written, " ", decimal_buffer, " ", unsigned_seed.bit_length());

    uint256 small_unsigned = uint256_from_u64(10ull);
    uint256 unsigned_sum = unsigned_seed.add(small_unsigned);
    uint256 unsigned_difference = unsigned_sum.subtract(small_unsigned);
    written = unsigned_sum.to_decimal(decimal_buffer, sizeof(decimal_buffer));
    println("ADD ", written, " ", decimal_buffer,
            " ", unsigned_difference.equal(unsigned_seed));

    uint256 two_to_sixty_four = uint256_power_of_two(64);
    uint256 two_to_one_twenty_eight = uint256_power_of_two(128);
    uint256 two_to_two_fifty_five = uint256_power_of_two(255);
    uint256 doubled_top_limb = two_to_two_fifty_five.add(two_to_two_fifty_five);
    uint256 unsigned_maximum = doubled_top_limb.subtract(uint256_from_u64(1ull));
    println("BITS ", two_to_sixty_four.bit_length(), " ",
            two_to_one_twenty_eight.bit_length(), " ",
            two_to_two_fifty_five.bit_length(), " ",
            unsigned_maximum.bit_length());

    written = unsigned_maximum.to_decimal(decimal_buffer, sizeof(decimal_buffer));
    println("MAX ", written, " ", decimal_buffer);

    uint256 wrapped = unsigned_zero.subtract(uint256_from_u64(1ull));
    written = wrapped.to_decimal(decimal_buffer, sizeof(decimal_buffer));
    println("WRAP ", written, " ", decimal_buffer);

    int256 positive_signed = int256_from_u64(1000ull);
    int256 negative_signed = int256_from_negative_u64(42ull);
    int256 signed_sum = positive_signed.add(negative_signed);
    int256 signed_difference = positive_signed.subtract(int256_from_u64(42ull));
    written = negative_signed.to_decimal(decimal_buffer, sizeof(decimal_buffer));
    println("NEGATIVE ", written, " ", decimal_buffer,
            " ", negative_signed.is_negative(), " ", negative_signed.bit_length());
    written = signed_sum.to_decimal(decimal_buffer, sizeof(decimal_buffer));
    println("SIGNED_ADD ", written, " ", decimal_buffer,
            " ", signed_sum.equal(signed_difference));

    int256 deeply_negative = int256_from_negative_u64(18446744073709551615ull);
    written = deeply_negative.to_decimal(decimal_buffer, sizeof(decimal_buffer));
    println("SIGNED_MIN ", written, " ", decimal_buffer,
            " ", deeply_negative.bit_length());

    return 0;
}
