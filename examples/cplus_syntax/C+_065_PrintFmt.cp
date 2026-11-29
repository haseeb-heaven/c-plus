/* C+ syntax 065: exact-placement printing with `{}` placeholders.
 * print_fmt() copies every literal byte verbatim and replaces each `{}`
 * with the next value in order; it inserts no automatic spaces and emits no
 * newline.  println_fmt() is identical but appends one trailing newline.
 * Both accept the same scalar/string types as print() and support up to
 * 16 values.  A placeholder/value count mismatch fails closed with a
 * deterministic runtime diagnostic rather than reading a missing value.
 * See examples/cplus_syntax/C+_019_PrintFormatting.cp for the space-inserting
 * print()/println() spelling.
 * Build: c+ <file> --default --sanitize=none -I. -o /tmp/syn
 */
#include "cplus/cplus.h"

int main(void) {
    int first_value = 1;
    int second_value = 2;
    int third_value = 3;
    const char *first_label = "data1";
    const char *second_label = "data2";
    const char *third_label = "data3";

    print_fmt("Hello value {} value {} value {}, {},{},{}",
              first_value, second_value, third_value,
              first_label, second_label, third_label);
    println("");

    println_fmt("JOIN {}{}{}", first_label, second_label, third_label);

    char mutable_label_buffer[] = "data4";
    char *mutable_label = mutable_label_buffer;
    char grade_letter = 'B';
    double average_weight = 12.5;
    unsigned int sample_count = 9u;
    long total_count = 12L;
    unsigned long long large_count = 33ULL;
    _Bool is_ready = 1;

    println_fmt("GRADE {} READY {} WEIGHT {}", grade_letter, is_ready,
                average_weight);
    println_fmt("COUNT {} LONG {} LARGE {}", sample_count, total_count,
                large_count);
    println_fmt("MUTABLE {}", mutable_label);
    println_fmt("BRACES { literal } literal");
    println_fmt("literal-only");

    println_fmt("SIXTEEN {} {} {} {} {} {} {} {} {} {} {} {} {} {} {} {}",
                1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16);

    print_fmt("NO NEWLINE {}", third_value);
    println_fmt(" END");
    return 0;
}
