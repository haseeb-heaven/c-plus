#include "cplus/cplus.h"
#include "stdlib/cplus_stl/template_runtime.hp"

int main(void) {
    std::vector<double, arena> numbers;
    numbers.push(1.5);
    numbers.push(2.25);
    numbers.push(3.5);
    numbers.push(4.5);
    numbers.push(5.5);
    numbers.insert(2u, 9.25);
    numbers.erase(1u);
    numbers.remove(3.5);
    std::vector<int, stack> stacked;
    std::vector<int, data_stack> persistent;
    std::vector<int, scope> scoped;
    std::vector<int> defaults;
    stacked.push_back(7);
    persistent.add(8);
    scoped.push(9);
    defaults.push(10);
    defaults.add(20);
    defaults.set(0u, 11);
    int popped = defaults.pop();
    printf("TEMPLATE_VECTOR len=%zu first=%.2f last=%.2f find=%ld contains=%d\n",
           numbers.len(), numbers.first(), numbers.last(),
           numbers.find(9.25), numbers.contains(2.25));
    printf("TEMPLATE_POLICIES %d %d %d\n", stacked.first(), persistent.last(),
           (int)scoped.len());
    printf("TEMPLATE_DEFAULT len=%zu first=%d get=%d popped=%d empty=%d\n",
           defaults.len(), defaults.first(), defaults.get(0u), popped,
           defaults.is_empty());
    std::string<arena> name = "Haseeb";
    name.append(" Heaven");
    name.push('!');
    name.replace("Heaven", "Developer");
    name.remove(0u, 2u);
    int name_matches = name.compare("seeb Developer!") == 0;
    char popped_char = name.pop();
    printf("TEMPLATE_STRING len=%zu first=%c last=%c find=%ld contains=%d value=%s popped=%c\n",
           name.len(), name.first(), name.last(), name.find("Dev"),
           name.contains("Developer"), name.c_str(), popped_char);
    std::string<data_stack> growing = "A";
    const char *anchor = growing.c_str();
    size_t i = 0u;
    while (i < 64u) {
        growing.push('B');
        ++i;
    }
    printf("TEMPLATE_STRING_STABLE len=%zu stable=%d\n", growing.len(),
           anchor == growing.c_str());
    char string_at = name.at(0u);
    name.drop();
    growing.drop();
    std::map<int, double, arena> scores;
    int score_set = scores.set(1, 1.5);
    int score_add = scores.add(2, 2.5);
    int score_insert = scores.insert(4, 4.5);
    int score_erased = scores.erase(4);
    int score_replace = scores.set(1, 3.5);
    int score_keys[2];
    double score_values[2];
    size_t score_count = scores.keys(score_keys, 2u);
    scores.values(score_values, 2u);
    int found_second = scores.find(2, &score_values[0]);
    score_values[0] = 3.5;
    size_t score_len = scores.len();
    int score_removed = scores.remove(2);
    printf("TEMPLATE_MAP len=%zu first=%d last=%d get=%.2f found=%d removed=%d keys=%zu,%zu values=%.2f,%.2f set=%d,%d,%d\n",
           score_len, scores.first(), scores.last(), scores.get(1),
           found_second, score_removed, score_count,
           (size_t)(score_count > 1u ? score_keys[1] : 0u), score_values[0],
           score_count > 1u ? score_values[1] : 0.0,
           score_set, score_add, score_replace);
    std::map<int, std::string<scope>, scope> users;
    int user_set = users.set(1, "Haseeb");
    int user_add = users.add(2, "Ali");
    const char *first_user = users.get(1);
    int user_insert = users.insert(3, "Sara");
    int user_replace = users.set(2, "Amina");
    const char *second_user = users.get(2);
    char second_initial = second_user[0];
    int second_length = (int)strlen(second_user);
    size_t user_count = users.len();
    int user_contains = users.contains(2);
    int user_removed = users.erase(2);
    int user_stable = first_user == users.get(1);
    printf("TEMPLATE_NESTED_MAP len=%zu user=%s second=%c,%d stable=%d contains=%d removed=%d empty=%d set=%d,%d,%d,%d\n",
           user_count, first_user, second_initial, second_length, user_stable,
           user_contains, user_removed, users.is_empty(), user_set, user_add,
           user_insert, user_replace);
    scores.drop();
    users.drop();
    std::string<arena> old_text = "old";
    std::string<arena> new_text = "new";
    old_text.drop();
    new_text.append("er");
    int text_safe = strcmp(new_text.c_str(), "newer") == 0;
    std::vector<int, stack> old_values;
    std::vector<int, stack> new_values;
    old_values.push(1);
    new_values.push(2);
    old_values.drop();
    new_values.push(3);
    int vector_safe = new_values.len() == 2u && new_values.last() == 3;
    std::map<int, int, data_stack> old_map;
    std::map<int, int, data_stack> new_map;
    old_map.set(1, 10);
    new_map.set(2, 20);
    old_map.drop();
    new_map.set(3, 30);
    int map_safe = new_map.len() == 2u && new_map.get(3) == 30;
    printf("TEMPLATE_SCOPE_ORDER text=%d vector=%d map=%d\n",
           text_safe, vector_safe, map_safe);
    new_text.drop();
    new_values.drop();
    new_map.drop();
    return string_at == 's' && name_matches && score_insert == 1 &&
           score_erased == 1 && user_insert == 1 && user_removed == 1 ? 0 : 1;
}
