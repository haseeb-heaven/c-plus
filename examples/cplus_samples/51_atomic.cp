// C+ advanced atomic wrappers demo - issue #251.
// Portable 32-bit atomics over inline values using compiler __atomic builtins.

#include "cplus/cplus.h"
#include "stdlib/advanced_atomic.hp"

int main(void) {
    atomic_int32 signed_counter = atomic_int32();
    atomic_uint32 unsigned_counter = atomic_uint32();
    signed_counter.init(10);
    unsigned_counter.init(20u);

    println("INITIAL ", signed_counter.load(), " ", unsigned_counter.load());

    int32_t signed_before_add = signed_counter.fetch_add(5);
    uint32_t unsigned_before_add = unsigned_counter.fetch_add(7u);
    println("ADD ", signed_before_add, " ", signed_counter.load(), " ", unsigned_before_add, " ",
            unsigned_counter.load());

    int32_t signed_expected_match = 15;
    int32_t signed_expected_fail = 15;
    uint32_t unsigned_expected_match = 27u;
    uint32_t unsigned_expected_fail = 27u;
    int signed_match_ok = signed_counter.compare_exchange(&signed_expected_match, 42);
    int signed_fail_ok = signed_counter.compare_exchange(&signed_expected_fail, 42);
    int unsigned_match_ok = unsigned_counter.compare_exchange(&unsigned_expected_match, 88u);
    int unsigned_fail_ok = unsigned_counter.compare_exchange(&unsigned_expected_fail, 88u);
    println("CAS ", signed_match_ok, " ", signed_expected_match, " ", signed_counter.load(), " ",
            signed_fail_ok, " ", signed_expected_fail);
    println("UCAS ", unsigned_match_ok, " ", unsigned_expected_match, " ", unsigned_counter.load(),
            " ", unsigned_fail_ok, " ", unsigned_expected_fail);

    signed_counter.store(-3);
    unsigned_counter.store(99u);
    println("STORE ", signed_counter.load(), " ", unsigned_counter.load());

    atomic_int32 default_signed = atomic_int32();
    atomic_uint32 default_unsigned = atomic_uint32();
    println("DEFAULT ", default_signed.load(), " ", default_unsigned.load(), " ",
            sizeof(atomic_int32), " ", sizeof(int32_t), " ", sizeof(atomic_uint32), " ",
            sizeof(uint32_t));
    return 0;
}
