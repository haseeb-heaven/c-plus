/* C+ syntax 022: cplus_new_array, loop initialization and automatic drop.
 * Build: c+ <file> --default --sanitize=none -o /tmp/syn
 * Expected stdout (exact):
 *   ARRAY len=4 sum=10 first=1 last=4
 */
#include <stdio.h>
#include "cplus/cplus.h"

int main(void) {
    managed int *values = cplus_new_array(int, 4);
    int total = 0;

    for (auto index = 0; index < values.len; index++) {
        values[index] = (int)index + 1;
    }
    for (auto value : values) {
        total += value;
    }
    printf("ARRAY len=%d sum=%d first=%d last=%d\n",
           values.len, total, values[0], values[3]);
    return 0;   /* managed buffer dropped automatically at scope exit */
}
