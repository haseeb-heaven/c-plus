/* StdLibs: growable vector<T, [policy]> with zero-heap arena/data_stack storage.
 *
 * Build & run (from repo root):
 *   ./build/c+ examples/stdlibs/vectors.cp -o /tmp/vectors
 *   /tmp/vectors
 */
#include "stdlib/ctl/vector.hp"

int main(void) {
    vector<int, data_stack> nums;
    nums.push(10);
    nums.push(20);
    nums.push(30);

    println("Count is {}, middle is {}", nums.length(), nums.at(1));
    println("Vector is {}", nums);
    return 0;
}
