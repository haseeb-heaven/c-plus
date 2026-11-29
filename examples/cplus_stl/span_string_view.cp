/* C+ STL side by side: span / string_view
 *
 * OLD C++ (reference only; this compiler rejects std:: and templates):
 *   int readings[] = {10, 20, 30};
 *   std::span<int> reading_span(readings);
 *   int second_value = reading_span[1];
 *   std::string_view borrowed("Hello, world");
 *
 * NEW C+: both types are borrow-only views, so they own no bytes and take no
 * memory policy.  The C array is the std::span backing store (the C++ form is
 * the same array), not a replacement for std::array.  C+ has no operator[]
 * overloading, so at()/size() are the view accessors.  The owned string that
 * the view borrows uses the arena constructor macro (stdlib/string_policy.hp).
 *   ctl_span reading_span;
 *   ctl_span_init_unsafe(&reading_span, readings, 3, sizeof(int), &view_error);
 *   string sentence = string_arena("Hello, world");
 *   string_view borrowed = sentence.to_view();
 *
 * Expected stdout (exact):
 *   SPAN 3 SECOND 20
 *   VIEW 12 MATCH 1
 */
#include "cplus/cplus.h"
#include "stdlib/ctl_span.hp"
#include "stdlib/string_policy.hp"

int main(void) {
    int readings[] = {10, 20, 30};
    error view_error = error();
    ctl_span reading_span;
    ctl_span_init_unsafe(&reading_span, readings, 3, sizeof(int), &view_error);
    size_t span_size = ctl_span_size(&reading_span);
    int *second_item = (int *)ctl_span_at(&reading_span, 1, &view_error);
    int second_value = second_item != (int *)0 ? *second_item : -1;

    string sentence = string_arena("Hello, world");
    string_view borrowed = sentence.to_view();
    size_t view_size = borrowed.size();
    int says_hello = borrowed.equals("Hello, world");

    println("SPAN", span_size, "SECOND", second_value);
    println("VIEW", view_size, "MATCH", says_hello);
    return 0;
}
