/* C+ STL side by side: span / string_view
 *
 * OLD C++:
 *   int readings[] = {10, 20, 30};
 *   std::span<int> reading_span(readings);
 *   int second_value = reading_span[1];
 *   std::string_view borrowed("Hello, world");
 *
 * NEW C+: both literal templates are borrowed views and take no policy.
 *   std::span<int> reading_span(readings, 3);
 *   const char *sentence_text = sentence.c_str();
 *   std::string_view<char> borrowed = sentence_text;
 *
 * Expected stdout (exact):
 *   SPAN 3 SECOND 20
 *   VIEW 12 MATCH 1
 */
#include "cplus/cplus.h"
#include "stdlib/cplus_stl/template_runtime.hp"

int main(void) {
    int readings[] = {10, 20, 30};
    std::span<int> reading_span(readings, 3);
    size_t span_size = reading_span.size();
    int second_value = reading_span.at(1);

    std::string<arena> sentence = "Hello, world";
    const char *sentence_text = sentence.c_str();
    std::string_view<char> borrowed = sentence_text;
    size_t view_size = borrowed.size();
    int says_hello = borrowed.contains("Hello, world");

    println("SPAN", span_size, "SECOND", second_value);
    println("VIEW", view_size, "MATCH", says_hello);
    return 0;
}
