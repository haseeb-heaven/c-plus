// C+ concrete variant safety wrappers demo - issue #251.
// Inline payloads with presence tags; no heap and no allocator calls.

#include "cplus/cplus.h"
#include "stdlib/advanced_variant.hp"

int main(void) {
    result_double successful = result_double_ok(2.5);
    result_double failed = result_double_fail();
    double result_payload = 0.0;
    successful.get(&result_payload);
    println("RESULT ", successful.is_ok(), " ", result_payload,
            " ", failed.value_or(9.5));
    failed.get(&result_payload);
    println("RESULTFAIL ", failed.is_ok(), " ", failed.value_or(9.5));
    successful.reset();
    println("RESULTRESET ", successful.is_ok(), " ", successful.value_or(1.25));

    optional_double present = optional_double_some(3.75);
    optional_double absent = optional_double_none();
    double optional_payload = 0.0;
    present.get(&optional_payload);
    println("OPTIONAL ", present.has_value(), " ", optional_payload,
            " ", absent.value_or(7.5));
    absent.get(&optional_payload);
    println("OPTIONALFAIL ", absent.has_value(), " ", absent.value_or(7.5));
    present.reset();
    println("OPTIONALRESET ", present.has_value(), " ", present.value_or(7.5));

    variant_string_int number = variant_string_int_from_int(11);
    variant_string_int text = variant_string_int_from_text("variant");
    variant_string_int empty = variant_string_int_none();
    int integer_payload = 0;
    number.get_int(&integer_payload);
    println("VARIANT ", number.kind(), " ", integer_payload,
            " ", text.kind(), " ", text.as_text());
    text.get_int(&integer_payload);
    println("VARIANTFAIL ", empty.kind(), " ", integer_payload,
            " ", number.value_or_text("fallback"));
    text.reset();
    println("VARIANTRESET ", text.kind(), " ", text.value_or_text("fallback"));

    return 0;
}
