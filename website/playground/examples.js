/* Preloaded C+ examples for the playground. All snippets match verified project examples. */
window.CPLUS_EXAMPLES = [
  {
    id: "hello",
    name: "Hello World",
    description: "Hello World using the C+ stdlib string type and println.",
    code: [
      '/* Hello World with the C+ stdlib. */',
      '#include "stdlib/ctl/string.hp"',
      '',
      'int main(void) {',
      '    string<arena> greeting = "Hello";',
      '    greeting.append(", C+!");',
      '    size_t len = greeting.length();',
      '',
      '    println("Greeting: {} (length {})", greeting, len);',
      '    return 0;',
      '}'
    ].join("\n")
  },
  {
    id: "checked-access",
    name: "Checked access contract",
    description: "Compile-time bounds proof plus a runtime guard through .at() and try/catch.",
    code: [
      '/* Checked access: a bad index raises a catchable error. */',
      '#include "stdlib/ctl/array.hp"',
      '',
      'int main(int argc, char **argv) {',
      '    (void)argv;',
      '    array<int, 3, stack> values = {10, 20, 30};',
      '',
      '    size_t index = (size_t)argc + 9u;',
      '    try {',
      '        println("{}", values.at(index));',
      '    } catch (Exception err) {',
      '        println("Caught: {}", err.message);',
      '    }',
      '    return 0;',
      '}'
    ].join("\n")
  },
  {
    id: "raii-drop",
    name: "RAII drop()",
    description: "A class with a constructor, methods, and deterministic drop() at scope exit.",
    code: [
      '/* Deterministic cleanup with class and drop(). */',
      '#include "stdlib/ctl/array.hp"',
      '',
      'class Counter {',
      '    int value;',
      '',
      '    Counter(int start) { this->value = start; }',
      '    void add(int amount) { this->value += amount; }',
      '    int get(void) { return this->value; }',
      '    void drop(void) { println("Counter drop value={}", this->value); }',
      '};',
      '',
      'int main(void) {',
      '    Counter counter = Counter(10);',
      '    counter.add(5);',
      '    println("counter={}", counter.get());',
      '    return 0;',
      '}'
    ].join("\n")
  },
  {
    id: "zero-heap",
    name: "Zero-heap containers",
    description: "array, vector, and string with stack, data_stack, and arena storage policies.",
    code: [
      '/* Zero-heap containers with explicit storage policies. */',
      '#include "stdlib/ctl/array.hp"',
      '#include "stdlib/ctl/vector.hp"',
      '#include "stdlib/ctl/string.hp"',
      '',
      'int main(void) {',
      '    array<int, 3, stack> arr = {10, 20, 30};',
      '    println("Array: {}", arr);',
      '',
      '    vector<int, data_stack> nums;',
      '    nums.push(1);',
      '    nums.push(2);',
      '    size_t len = nums.length();',
      '    println("Vector: {} (len={})", nums, len);',
      '',
      '    string<arena> name = "Hello";',
      '    name.append(", C+!");',
      '    println("Greeting: {}", name);',
      '    return 0;',
      '}'
    ].join("\n")
  }
];
