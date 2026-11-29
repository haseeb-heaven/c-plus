/* C+ syntax 060: modern C+ containers allocate internally; user code only
 * writes ordinary constructor and method calls.  No raw allocation, pointer
 * arithmetic or manual release appears in this example.
 * Build: c+ <file> --default --no-werror --sanitize=none -I. -o /tmp/syn
 * Expected stdout (exact):
 *   LABEL modern SIZE 6
 *   VALUES 3 FIRST 7 LAST 9
 */
#include "cplus/cplus.h"
#include "stdlib/string.hp"
#include "stdlib/vector.hp"

int main(void) {
    string label = string("modern");
    vector values = vector();
    values.push_back(7);
    values.push_back(8);
    values.push_back(9);

    println("LABEL", label.c_str(), "SIZE", label.size());
    println("VALUES", values.size(), "FIRST", values.at(0),
            "LAST", values.at(values.size() - 1));
    return 0;
}
