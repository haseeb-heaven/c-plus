#include "cplus/cplus.h"
#include "stdlib/cplus_stl/template_runtime.hp"

int main(void) {
    std::set<int, arena> ordered;
    std::multiset<int, stack> multi;
    std::flat_set<int, data_stack> flat;
    std::flat_multiset<int, scope> flat_multi;
    std::btree_set<int, arena> tree;
    std::unordered_set<int, stack> hashed;
    ordered.push(2); ordered.push(1); ordered.push(2);
    multi.push(2); multi.push(1); multi.push(2);
    flat.push(2); flat.push(1); flat.push(2);
    flat_multi.push(2); flat_multi.push(1); flat_multi.push(2);
    tree.push(2); tree.push(1); tree.push(2);
    hashed.push(2); hashed.push(1); hashed.push(2);
    int set_alias_ok = ordered.min() == 1 && ordered.max() == 2;
    int multi_removed = multi.remove(2);
    multi.push(1); multi.push(1);
    int multi_pop = multi.pop();
    int ok = set_alias_ok && ordered.len() == 2u && ordered.first() == 1 && ordered.contains(2) &&
             multi.len() == 2u && flat.len() == 2u && flat.first() == 1 &&
             flat_multi.len() == 3u && tree.len() == 2u && tree.contains(1) &&
             hashed.len() == 2u && hashed.contains(2) && ordered.erase(2) == 1 &&
             multi_removed == 2 && multi_pop == 1 && multi.len() == 2u &&
             flat.pop() == 1 && tree.pop() == 1 &&
             flat_multi.erase(2) == 2 && hashed.erase(1) == 1 &&
             ordered.len() == 1u && multi.len() == 2u && flat.len() == 1u &&
             flat_multi.len() == 1u && tree.len() == 1u && hashed.len() == 1u;
    printf("SETS %d\n", ok);
    return 0;
}
