/* StdLibs 003: growable vector<T, [policy]> with zero-heap data_stack/arena storage.
 *
 * Build & run (from repo root):
 *   ./build/c+ examples/stdlibs/example_003_vectors.cp -o /tmp/ex3 && /tmp/ex3
 */
#include "stdlib/ctl/vector.hp"

int main(void) {
    vector<int, data_stack> nums;
    nums.push(10);
    nums.push(20);
    nums.push(30);

    int last = nums.pop();
    println("Popped {}, remaining={}", last, nums);
    return 0;
}
