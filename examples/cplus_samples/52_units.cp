// C+ dimensional value types demo - issue #251.
// Explicit construction, checked division and unit conversions.

#include "cplus/cplus.h"
#include "stdlib/advanced_units.hp"

int main(void) {
    Meters distance = Meters(100.0);
    Seconds duration = Seconds(20.0);
    MetersPerSecond velocity = MetersPerSecond(0.0);

    int divided_ok = meters_divide_checked(&distance, &duration, &velocity);
    println("UNITS ", divided_ok, " ", velocity.value());

    Seconds zero_duration = Seconds(0.0);
    MetersPerSecond untouched = MetersPerSecond(7.0);
    int zero_ok = meters_divide_checked(&distance, &zero_duration, &untouched);
    println("ZERO ", zero_ok, " ", untouched.value());

    Kilometers kilometers = Kilometers(2.5);
    Meters converted_meters = kilometers_to_meters(&kilometers);
    Milliseconds milliseconds = Milliseconds(1500.0);
    Seconds converted_seconds = milliseconds_to_seconds(&milliseconds);
    println("CONVERT ", converted_meters.value(), " ", converted_seconds.value());

    Meters walked = distance.add(Meters(50.0));
    Seconds elapsed = duration.add(Seconds(5.0));
    println("ADD ", walked.value(), " ", elapsed.value());

    Kilometers back_to_kilometers = meters_to_kilometers(&converted_meters);
    Milliseconds back_to_milliseconds = seconds_to_milliseconds(&converted_seconds);
    println("ROUNDTRIP ", back_to_kilometers.value(), " ", back_to_milliseconds.value());

    MetersPerSecond from_null_out = MetersPerSecond(0.0);
    int another_ok = meters_divide_checked(&walked, &elapsed, &from_null_out);
    println("SECOND ", another_ok, " ", from_null_out.value());

    println("SIZES ", sizeof(Meters), " ", sizeof(Seconds),
            " ", sizeof(MetersPerSecond), " ", sizeof(Kilometers),
            " ", sizeof(Milliseconds));

    return 0;
}
