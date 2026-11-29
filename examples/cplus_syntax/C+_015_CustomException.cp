/* C+_015_CustomException.cp - ADVANCED: try / throw / catch with a custom
 * exception record (code and message) instead of a bare integer.
 * Build: c+ <file> --default --sanitize=none -o /tmp/syn
 * Expected stdout (exact):
 *   custom before
 *   custom caught 73 quota-exceeded
 *   custom done
 */
#include "cplus/cplus.h"

typedef struct QuotaError {
    int code;
    const char *message;
} QuotaError;

static QuotaError quota_exceeded = {73, "quota-exceeded"};

static int raise_quota_error(void) {
    throw quota_exceeded.code; /* code + message come from the custom record */
    return 0;
}

int main(void) {
    println("custom before");
    try {
        raise_quota_error();
        println("custom unreachable");
    } catch (Exception caught) {
        println("custom caught", caught.code, quota_exceeded.message);
    }
    println("custom done");
    return 0;
}
