// C+ Structure-of-Arrays demo - issue #251 (SoA3i).
// Fixed-capacity int/double/int columns with push, len, at, sum, clear and an
// AoS-to-SoA copy. All storage is inline; no heap and no element movement.

#include "cplus/cplus.h"
#include "stdlib/advanced_soa.hp"

int main(void) {
    SoA3i columns = SoA3i();

    int first_ok = columns.push(10, 1.5, 100);
    int second_ok = columns.push(20, 2.25, 200);
    int third_ok = columns.push(30, 3.75, 300);
    println("PUSH ", first_ok, " ", second_ok, " ", third_ok, " ", columns.len());

    int fetched_key = 0;
    double fetched_value = 0.0;
    int fetched_tag = 0;
    int found = columns.at(1, &fetched_key, &fetched_value, &fetched_tag);

    int ignored_key = 0;
    double ignored_value = 0.0;
    int ignored_tag = 0;
    int out_of_range = columns.at(99, &ignored_key, &ignored_value, &ignored_tag);
    println("AT ", found, " ", fetched_key, " ", fetched_value, " ", fetched_tag,
            " ", out_of_range, " ", columns.key_at(2), " ", columns.value_at(0),
            " ", columns.tag_at(2));

    println("SUM ", columns.sum());

    SoA3iRecord source_records[3] = {
        SoA3iRecord(41, 4.5, 401),
        SoA3iRecord(42, 5.5, 402),
        SoA3iRecord(43, 6.5, 403)
    };
    columns.clear();
    int copy_ok = columns.copy_from_aos(source_records, 3);
    println("COPY ", copy_ok, " ", columns.len(), " ", columns.key_at(0),
            " ", columns.value_at(2), " ", columns.tag_at(1), " ", columns.sum());

    SoA3iRecord *missing_records = NULL;
    int null_copy_ok = columns.copy_from_aos(missing_records, 1);
    int oversized_copy_ok = columns.copy_from_aos(source_records,
                                                  CPLUS_SOA3I_CAPACITY + 1);
    println("COPY_REJECT ", null_copy_ok, " ", oversized_copy_ok);

    columns.clear();
    println("CLEAR ", columns.len(), " ", columns.sum());

    return 0;
}
