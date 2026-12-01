/* C+_019_PrintFormatting.cp - ADVANCED: println() with no format string and
 * several C types (integer, double, char, bool, string, size_t).
 * Build: c+ <file> --default --sanitize=none -o /tmp/syn
 * Expected stdout (exact):
 *   label sensor count 3 weight 12.5
 *   grade B ready true length 6
 *   mixed 3 + 12.5 = 15.5
 */
#include "cplus/cplus.h"

int main(void) {
    int item_count = 3;
    double average_weight = 12.5;
    char grade_letter = 'B';
    _Bool is_ready = 1;
    const char *sensor_label = "sensor";
    size_t label_length = 6;

    println("label", sensor_label, "count", item_count, "weight", average_weight);
    println("grade", grade_letter, "ready", is_ready, "length", label_length);
    println("mixed", item_count, "+", average_weight, "=",
          (double)item_count + average_weight);
    return 0;
}
