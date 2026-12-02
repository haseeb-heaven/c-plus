/* C+ syntax 001: .len, range-for, checked index.
 * Expected output:
 *   fixed 3
 *   fixed sum 60
 *   managed 5 sum 15
 *   index 3 -> 4
 */
#include "cplus/cplus.h"

int main(void) {
    int fixed[] = {10, 20, 30};
    println("fixed", fixed.len);
    int sum = 0;
    for (auto v : fixed)
        sum += v;
    println("fixed sum", sum);
    managed int *m = cplus_new_array(int, 5);
    for (auto i = 0; i < m.len; i++)
        m[i] = (int)i + 1;
    int msum = 0;
    for (auto v : m)
        msum += v;
    println("managed", m.len, "sum", msum);
    size_t idx = 3;
    println("index", idx, "->", m[idx]);
    return 0;
}
