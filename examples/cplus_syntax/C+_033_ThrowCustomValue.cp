/* C+_033_ThrowCustomValue.cp - ADVANCED: throw a code taken from a custom
 * fault record and pair it with that record's message in the handler.
 * Two records select two different thrown values.
 * Build: c+ <file> --default --sanitize=none -o /tmp/syn
 * Expected stdout (exact):
 *   VALUE 73 over-voltage
 *   VALUE 74 device-offline
 */
#include "cplus/cplus.h"

typedef struct LimitFault {
    int limit_code;
    const char *limit_message;
} LimitFault;

static LimitFault voltage_fault = {73, "over-voltage"};
static LimitFault device_fault = {74, "device-offline"};

static void check_limit(int use_voltage) {
    if (use_voltage != 0) {
        throw voltage_fault.limit_code;
    }
    throw device_fault.limit_code;
}

int main(void) {
    try {
        check_limit(1);
    } catch (Exception voltage_caught) {
        println("VALUE", voltage_caught.code, voltage_fault.limit_message);
    }
    try {
        check_limit(0);
    } catch (Exception device_caught) {
        println("VALUE", device_caught.code, device_fault.limit_message);
    }
    return 0;
}
