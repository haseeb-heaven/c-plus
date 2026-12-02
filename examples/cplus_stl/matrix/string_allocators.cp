/* C+ STL Allocator Matrix: string across default, arena, pool, datastack.
 * Expected stdout: STRING_MATRIX_OK
 */
#include "stdlib/cplus_stl/string.hp"

int main(void) {
    string name = "Heaven";
    name.append(" Mir");
    name.push('!');
    size_t length = name.size();
    bool is_empty = name.empty();
    if (!name.equals("Heaven Mir!") || length != 11u || is_empty)
        return 1;
    name.clear();
    if (!name.empty())
        return 2;

    string<arena> sa = "Arena";
    sa.append("OK");
    string<pool> sp = "Pool";
    sp.push('!');
    string<datastack> sd = "DataStack";
    if (!sa.equals("ArenaOK") || !sp.equals("Pool!") || !sd.contains("Stack"))
        return 3;

    println("STRING_MATRIX_OK");
    return 0;
}
