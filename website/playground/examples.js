/* Preloaded C+ examples for the playground (copied from examples/). */
window.CPLUS_EXAMPLES = [
  {
    "id": "hello",
    "name": "Hello World (string)",
    "code": "/* C+ STL side by side: string\n *\n * C++:\n *   string greeting = \"Hello\";\n *   greeting.append(\", world\");\n *   size_t word_position = greeting.find(\"world\");\n *\n * C+: the literal C+ template adds arena storage. Segmented growth keeps\n * existing character addresses stable and uses no process heap.\n *   string<arena> greeting = \"Hello\";\n *   greeting.append(\", world\");\n *\n * Expected stdout (exact):\n *   TEXT Hello, world SIZE 12\n *   SAME true FIND 7\n */\n#include \"stdlib/ctl/string.hp\"\n\nint main(void) {\n    string<arena> greeting = \"Hello\";\n    greeting.append(\", world\");\n    size_t text_size = greeting.size();\n    bool same_text = greeting.compare(\"Hello, world\");\n    long word_position = greeting.find(\"world\");\n    println(\"TEXT\", greeting.c_str(), \"SIZE\", text_size);\n    println(\"SAME\", same_text, \"FIND\", word_position);\n\n    string<arena> growing = \"A\";\n    const char *anchor = growing.c_str();\n    size_t i = 0u;\n    while (i < 64u) {\n        growing.push('B');\n        ++i;\n    }\n    return anchor == growing.c_str() ? 0 : 1;\n}"
  },
  {
    "id": "array",
    "name": "Array (fixed, stack)",
    "code": "/* C+ STL side by side: array\n *\n * C++:\n *   array<int, 3> readings = {10, 20, 30};\n *   int middle_value = readings.at(1);\n *\n * C+: the fixed capacity keeps array<T, N> syntax; the optional\n * third policy argument is an additive C+ extension.\n *   array<int, 3, stack> readings = {10, 20, 30};\n *\n * Expected stdout (exact):\n *   COUNT 3 MIDDLE 20\n *   FIRST 10 LAST 30\n */\n#include \"stdlib/ctl/array.hp\"\n\nint main(void) {\n    array<int, 3, stack> readings = {10, 20, 30};\n    size_t item_count = readings.length();\n    int middle_value = readings.at(1);\n    int first_value = readings.front();\n    int last_value = readings.back();\n    println(\"COUNT\", item_count, \"MIDDLE\", middle_value);\n    println(\"FIRST\", first_value, \"LAST\", last_value);\n    return 0;\n}"
  },
  {
    "id": "vector",
    "name": "Vector (dynamic)",
    "code": "/* C+ STL: vector\n *\n *   vector<int> readings;              // default memory\n *   vector<int, arena> readings;       // explicit memory\n *   readings.push(10);\n *   int middle = readings.at(1);\n *\n * Expected stdout (exact):\n *   COUNT 3 MIDDLE 20\n *   FRONT 10 BACK 30\n */\n#include \"stdlib/ctl/vector.hp\"\n\nint main(void) {\n    vector<int> readings;\n    readings.push(10);\n    readings.push(20);\n    readings.push(30);\n    size_t count = readings.length();\n    int middle = readings.at(1);\n    int front = readings.front();\n    int back = readings.back();\n    println(\"COUNT\", count, \"MIDDLE\", middle);\n    println(\"FRONT\", front, \"BACK\", back);\n    return 0;\n}"
  },
  {
    "id": "stack",
    "name": "Stack (LIFO)",
    "code": "/* C+ STL side by side: stack\n *\n * C++:\n *   stack<int> pending;\n *   pending.push(10);\n *   int top_value = pending.top();\n *   pending.pop();\n *\n * C+: the literal C+ template adds DataStack-backed CTL storage.\n *   stack<int, data_stack> pending;\n *   pending.push(10);\n *   int popped_value = pending.pop();\n *\n * Expected stdout (exact):\n *   SIZE 3 TOP 30\n *   POPPED 30 REMAIN 2\n */\n#include \"stdlib/ctl/stack.hp\"\n\nint main(void) {\n    stack<int, data_stack> pending;\n    pending.push(10);\n    pending.push(20);\n    pending.push(30);\n    int top_value = pending.top();\n    size_t item_count = pending.size();\n    int popped_value = pending.pop();\n    println(\"SIZE\", item_count, \"TOP\", top_value);\n    println(\"POPPED\", popped_value, \"REMAIN\", pending.size());\n    return 0;\n}"
  },
  {
    "id": "queue",
    "name": "Queue (FIFO)",
    "code": "/* C+ STL side by side: queue\n *\n * C++:\n *   queue<int> pending;\n *   pending.push(10);\n *   int front_value = pending.front();\n *   pending.pop();\n *\n * C+: the literal C+ template adds DataStack-backed CTL storage.\n *   queue<int, data_stack> pending;\n *   pending.push(10);\n *   int popped_value = pending.pop();\n *\n * Expected stdout (exact):\n *   SIZE 3 FRONT 10\n *   POPPED 10 REMAIN 2\n */\n#include \"stdlib/ctl/queue.hp\"\n\nint main(void) {\n    queue<int, data_stack> pending;\n    pending.push(10);\n    pending.push(20);\n    pending.push(30);\n    int front_value = pending.front();\n    size_t item_count = pending.size();\n    int popped_value = pending.pop();\n    println(\"SIZE\", item_count, \"FRONT\", front_value);\n    println(\"POPPED\", popped_value, \"REMAIN\", pending.size());\n    return 0;\n}"
  },
  {
    "id": "set",
    "name": "Set (unique values)",
    "code": "/* C+ STL side by side: set\n *\n * C++:\n *   set<int> values{10, 20};\n *   values.insert(10);\n *   bool has_ten = values.count(10) != 0;\n *   values.erase(20);\n *\n * C+: the literal C+ template adds scope-reclaimed DataStack nodes.\n *   set<int, scope> values;\n *   values.insert(10);\n *\n * Expected stdout (exact):\n *   SIZE 2 HAS10 1 HAS9 0\n *   AFTER_REMOVE 1 HAS20 false\n */\n#include \"stdlib/ctl/set.hp\"\n\nint main(void) {\n    set<int, scope> values;\n    values.insert(10);\n    values.insert(20);\n    values.insert(10);\n    int has_ten = values.contains(10);\n    int has_nine = values.contains(9);\n    size_t item_count = values.size();\n    values.erase(20);\n    println(\"SIZE\", item_count, \"HAS10\", has_ten, \"HAS9\", has_nine);\n    println(\"AFTER_REMOVE\", values.size(), \"HAS20\", values.contains(20));\n    return 0;\n}"
  },
  {
    "id": "map",
    "name": "Map (key/value)",
    "code": "/* C+ STL side by side: map\n *\n * C++:\n *   map<int, int> scores;\n *   scores[1] = 100;\n *   int first_score = scores.at(1);\n *   scores.erase(1);\n *\n * C+: the literal C+ template preserves both key and value types and adds\n * scope-reclaimed DataStack nodes. find() is the nonfatal checked lookup.\n *   map<int, int, scope> scores;\n *   scores.insert({1, 100});\n *\n * Expected stdout (exact):\n *   SIZE 2 KEY1 100 HAS2 1\n *   AFTER_REMOVE 1 GET1_RC -1\n */\n#include \"stdlib/ctl/map.hp\"\n\nint main(void) {\n    map<int, int, scope> scores;\n    scores.insert({1, 100});\n    scores.insert({2, 200});\n    int first_score = scores.at(1);\n    int has_two = scores.contains(2);\n    size_t item_count = scores.size();\n    scores.erase(1);\n    int missing_value = -1;\n    scores.find(1, &missing_value);\n    println(\"SIZE\", item_count, \"KEY1\", first_score, \"HAS2\", has_two);\n    println(\"AFTER_REMOVE\", scores.size(), \"GET1_RC\", missing_value);\n    return 0;\n}"
  },
  {
    "id": "deque",
    "name": "Deque (double-ended)",
    "code": "/* C+ STL side by side: deque\n *\n * C++:\n *   deque<int> items;\n *   items.push(20);\n *   items.push_front(10);\n *   int popped_value = items.front();\n *   items.pop_front();\n *\n * C+: the literal C+ template adds arena-backed DataStack storage.\n *   deque<int, arena> items;\n *   items.push(20);\n *   int popped_value = items.pop_front();\n *\n * Expected stdout (exact):\n *   SIZE 3 FRONT 10 BACK 30\n *   POPPED 10 REMAIN 2\n */\n#include \"stdlib/ctl/deque.hp\"\n\nint main(void) {\n    deque<int, arena> items;\n    items.push(20);\n    items.push_front(10);\n    items.push(30);\n    int front_value = items.front();\n    int back_value = items.back();\n    size_t item_count = items.size();\n    int popped_value = items.pop_front();\n    println(\"SIZE\", item_count, \"FRONT\", front_value, \"BACK\", back_value);\n    println(\"POPPED\", popped_value, \"REMAIN\", items.size());\n    return 0;\n}"
  },
  {
    "id": "list",
    "name": "List (doubly-linked)",
    "code": "/* C+ STL side by side: list\n *\n * C++:\n *   list<int> items{20, 30};\n *   items.push_front(10);\n *   int popped_value = items.back();\n *   items.pop();\n *\n * C+: the literal C+ template adds scope-reclaimed DataStack nodes.\n *   list<int, scope> items;\n *   items.push(20);\n *   int popped_value = items.pop();\n *\n * Expected stdout (exact):\n *   SIZE 3 MIDDLE 20\n *   POPPED 30 REMAIN 2\n */\n#include \"stdlib/ctl/list.hp\"\n\nint main(void) {\n    list<int, scope> items;\n    items.push(20);\n    items.push(30);\n    items.push_front(10);\n    int middle_value = items.at(1);\n    size_t item_count = items.size();\n    int popped_value = items.pop();\n    println(\"SIZE\", item_count, \"MIDDLE\", middle_value);\n    println(\"POPPED\", popped_value, \"REMAIN\", items.size());\n    return 0;\n}"
  },
  {
    "id": "forward-list",
    "name": "Forward list",
    "code": "/* C+ STL side by side: forward list\n *\n * C++:\n *   std::forward_list<int> items;\n *   items.push_front(30);\n *   items.push_front(10);\n *   int front_value = items.front();\n *   items.pop_front();\n *\n * C+: unified list with trailing `forward` variant and DataStack memory.\n *   list<int, data_stack, type::forward> items;\n *   items.push_front(30);\n *   int popped_value = items.pop_front();\n *\n * Expected stdout (exact):\n *   SIZE 3 FRONT 10\n *   POPPED 10 REMAIN 2\n */\n#include \"stdlib/ctl/list.hp\"\n\nint main(void) {\n    list<int, data_stack, type::forward> items;\n    items.push_front(30);\n    items.push_front(20);\n    items.push_front(10);\n    int front_value = items.front();\n    size_t item_count = items.size();\n    int popped_value = items.pop_front();\n    println(\"SIZE\", item_count, \"FRONT\", front_value);\n    println(\"POPPED\", popped_value, \"REMAIN\", items.size());\n    return 0;\n}"
  },
  {
    "id": "priority-queue",
    "name": "Priority queue",
    "code": "/* C+ STL side by side: priority queue\n *\n * C++:\n *   std::priority_queue<int> ranked;\n *   ranked.push(30);\n *   ranked.push(10);\n *   int top_value = ranked.top();\n *   ranked.pop();\n *\n * C+: unified queue with arena memory and `priority` variant.\n *   queue<int, arena, type::priority> ranked;\n *   ranked.push(30);\n *   int popped_value = ranked.pop();\n *\n * Expected stdout (exact):\n *   SIZE 3 TOP 30\n *   POPPED 30 REMAIN 2\n */\n#include \"stdlib/ctl/queue.hp\"\n\nint main(void) {\n    queue<int, arena, type::priority> ranked;\n    ranked.push(30);\n    ranked.push(10);\n    ranked.push(20);\n    int top_value = ranked.top();\n    size_t item_count = ranked.size();\n    int popped_value = ranked.pop();\n    println(\"SIZE\", item_count, \"TOP\", top_value);\n    println(\"POPPED\", popped_value, \"REMAIN\", ranked.size());\n    return 0;\n}"
  },
  {
    "id": "unordered-map",
    "name": "Unordered map (hash)",
    "code": "/* C+ STL side by side: unordered map\n *\n * C++:\n *   std::unordered_map<const char *, int> word_counts;\n *   word_counts[\"alpha\"] = 1;\n *   int alpha_count = word_counts.at(\"alpha\");\n *   word_counts.erase(\"alpha\");\n *\n * C+: unified map with arena memory and `unordered` hash variant.\n *   map<const char *, int, arena, type::unordered> word_counts;\n *   word_counts.insert({\"alpha\", 1});\n *\n * Expected stdout (exact):\n *   SIZE 2 ALPHA 1 HASBETA 1\n *   AFTER_REMOVE 1 HASALPHA 0\n */\n#include \"stdlib/ctl/map.hp\"\n\nint main(void) {\n    map<const char *, int, arena, type::unordered> word_counts;\n    word_counts.insert({\"alpha\", 1});\n    word_counts.insert({\"beta\", 2});\n    int alpha_count = word_counts.at(\"alpha\");\n    int has_beta = word_counts.contains(\"beta\");\n    size_t item_count = word_counts.size();\n    word_counts.erase(\"alpha\");\n    println(\"SIZE\", item_count, \"ALPHA\", alpha_count, \"HASBETA\", has_beta);\n    println(\"AFTER_REMOVE\", word_counts.size(), \"HASALPHA\", word_counts.contains(\"alpha\"));\n    return 0;\n}"
  },
  {
    "id": "unordered-set",
    "name": "Unordered set (hash)",
    "code": "/* C+ STL side by side: unordered set\n *\n * C++:\n *   std::unordered_set<int> unique_ids{7, 3};\n *   unique_ids.insert(7);\n *   bool has_seven = unique_ids.count(7) != 0;\n *   unique_ids.erase(3);\n *\n * C+: unified set with arena memory and `unordered` hash variant.\n *   set<int, arena, type::unordered> unique_ids;\n *   unique_ids.insert(7);\n *\n * Expected stdout (exact):\n *   SIZE 2 HAS7 1 HAS4 0\n *   AFTER_REMOVE 1 HAS3 false\n */\n#include \"stdlib/ctl/set.hp\"\n\nint main(void) {\n    set<int, arena, type::unordered> unique_ids;\n    unique_ids.insert(7);\n    unique_ids.insert(3);\n    unique_ids.insert(7);\n    int has_seven = unique_ids.contains(7);\n    int has_four = unique_ids.contains(4);\n    size_t item_count = unique_ids.size();\n    unique_ids.erase(3);\n    println(\"SIZE\", item_count, \"HAS7\", has_seven, \"HAS4\", has_four);\n    println(\"AFTER_REMOVE\", unique_ids.size(), \"HAS3\", unique_ids.contains(3));\n    return 0;\n}"
  },
  {
    "id": "flat-map-set",
    "name": "Flat map / flat set",
    "code": "/* C+ STL side by side: flat map / flat set\n *\n * C++:\n *   std::flat_map<int, int> scores{{1, 100}, {2, 200}};\n *   std::flat_set<int> unique_ids{10, 20};\n *   int first_score = scores.at(1);\n *\n * C+: unified map/set with arena policy and `flat` variant.\n *   map<int, int, arena, type::flat> scores;\n *   set<int, arena, type::flat> unique_ids;\n *\n * Expected stdout (exact):\n *   MAP 2 KEY1 100\n *   SET 2 HAS10 1\n */\n#include \"stdlib/ctl/map.hp\"\n#include \"stdlib/ctl/set.hp\"\n\nint main(void) {\n    map<int, int, arena, type::flat> scores;\n    scores.insert({1, 100});\n    scores.insert({2, 200});\n    int first_score = scores.at(1);\n\n    set<int, arena, type::flat> unique_ids;\n    unique_ids.insert(10);\n    unique_ids.insert(20);\n    int has_ten = unique_ids.contains(10);\n\n    println(\"MAP\", scores.size(), \"KEY1\", first_score);\n    println(\"SET\", unique_ids.size(), \"HAS10\", has_ten);\n    return 0;\n}"
  },
  {
    "id": "checked-access",
    "name": "Checked access (try/catch)",
    "code": "/* Checked access: a bad index raises a catchable error. */\n#include \"stdlib/ctl/array.hp\"\n\nint main(int argc, char **argv) {\n    (void)argv;\n    array<int, 3, stack> values = {10, 20, 30};\n\n    size_t index = (size_t)argc + 9u;\n    try {\n        println(\"{}\", values.at(index));\n    } catch (Exception err) {\n        println(\"Caught: {}\", err.message);\n    }\n    return 0;\n}"
  },
  {
    "id": "raii-drop",
    "name": "RAII drop()",
    "code": "/* Deterministic cleanup with class and drop(). */\n#include \"stdlib/ctl/array.hp\"\n\nclass Counter {\n    int value;\n\n    Counter(int start) { this->value = start; }\n    void add(int amount) { this->value += amount; }\n    int get(void) { return this->value; }\n    void drop(void) { println(\"Counter drop value={}\", this->value); }\n};\n\nint main(void) {\n    Counter counter = Counter(10);\n    counter.add(5);\n    println(\"counter={}\", counter.get());\n    return 0;\n}"
  },
  {
    "id": "generic-swap",
    "name": "Generic swap (_Generic)",
    "code": "#include <stdio.h>\n\nstatic void swap_int(int *a, int *b) { int t = *a; *a = *b; *b = t; }\nstatic void swap_double(double *a, double *b) { double t = *a; *a = *b; *b = t; }\n#define SWAP(a, b) _Generic((a), int: swap_int, double: swap_double)(&(a), &(b))\n\nint main(void) {\n    int i1 = 1, i2 = 2;\n    double d1 = 1.5, d2 = 2.5;\n    SWAP(i1, i2);\n    SWAP(d1, d2);\n    printf(\"i=%d,%d d=%.1f,%.1f\\n\", i1, i2, d1, d2);\n    return 0;\n}"
  }
];
