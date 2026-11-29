/* Issue #250 migration example: modern C+ containers + RAII JSON.
 *
 * Demonstrates stdlib/vector.hp and stdlib/string.hp owned containers beside
 * stdlib/json.hp's RAII yyjson wrapper (json / json_view / json_builder).
 * Every owning local is dropped automatically at scope exit; no new keywords
 * and no C ABI changes are introduced.  Output is deterministic: the
 * companion gate diffs it byte-for-byte.
 *
 * Build (from the repository root):
 *   ./build-alpha/c+ build examples/stdlib_migration/containers_json.cp \
 *     --strict --sanitize=none -Ithird_party/yyjson -Lbuild/ext -lyyjson \
 *     -o build/stdlib_migration/containers_json
 */
#include <stdio.h>
#include <string.h>

#include "cplus/cplus.h"
#include "stdlib/error.hp"
#include "stdlib/json.hp"
#include "stdlib/string.hp"
#include "stdlib/vector.hp"

static int checks = 0;
static int failures = 0;

static void check(int ok, const char *label) {
    checks++;
    if (!ok) {
        failures++;
        printf("FAIL %s\n", label);
    }
}

int main(void) {
    error err = error();
    const char *source =
        "{\"id\":42,\"name\":\"cplus\",\"ok\":true,\"vals\":[1,2,3]}";
    int i;

    printf("STDLIB_MIGRATION containers_json\n");

    /* Owned string: RAII releases the checked-heap buffer at scope exit. */
    string label = string("cplus");
    check(label.valid() == 1, "string_valid");
    check(label.append("-stdlib") == 0, "string_append");
    check(label.size() == 12, "string_size");
    check(label.equals("cplus-stdlib") == 1, "string_value");
    printf("string %s len=%zu\n", label.c_str(), label.size());

    /* Owned vector: growth is checked; reads use the bounds-checked API. */
    vector values = vector();
    for (i = 1; i <= 4; i++)
        check(values.push_back(i * i) == 0, "vector_push");
    check(values.size() == 4, "vector_size");
    printf("vector size=%zu values=", values.size());
    for (i = 0; i < 4; i++) {
        int item = -1;
        check(values.at_checked((size_t)i, &item) == 0, "vector_at");
        printf(" %d", item);
    }
    printf("\n");

    /* Parsed document owns its yyjson tree; views only borrow from it. */
    {
        json doc = json(source, &err);
        json_view root = doc.root();
        json_view id_view = root.member("id");
        json_view name_view = root.member("name");
        json_view ok_view = root.member("ok");
        json_view vals_view = root.member("vals");
        int id = -1;
        int flag = -1;
        const char *name = (const char *)0;

        check(doc.valid() == 1, "json_parse");
        check(root.is_object() == 1, "json_root");
        check(id_view.get_int(&id, &err) == STDLIB_OK && id == 42, "json_int");
        check(name_view.get_string(&name, &err) == STDLIB_OK &&
                  name != (const char *)0 && strcmp(name, "cplus") == 0,
              "json_string");
        check(ok_view.get_bool(&flag, &err) == STDLIB_OK && flag == 1,
              "json_bool");
        check(vals_view.is_array() == 1 && vals_view.size() == 3,
              "json_array");
        printf("json id=%d name=%s ok=%d\n", id,
               name != (const char *)0 ? name : "?", flag);

        printf("json vals");
        for (i = 0; i < 3; i++) {
            json_view element = vals_view.at((size_t)i);
            int number = -1;
            check(element.get_int(&number, &err) == STDLIB_OK, "json_element");
            printf(" %d", number);
        }
        printf("\n");
    }

    /* Mutable document is also RAII-owned; the serialised buffer is freed. */
    {
        json_builder builder = json_builder();
        size_t length = 0;
        char *text;

        check(builder.valid() == 1, "builder_valid");
        check(builder.add_int("id", 42, &err) == STDLIB_OK, "builder_int");
        check(builder.add_string("name", "cplus", &err) == STDLIB_OK,
              "builder_string");
        check(builder.add_bool("ok", 1, &err) == STDLIB_OK, "builder_bool");
        text = builder.write(&length);
        check(text != (char *)0, "builder_write");
        printf("built %s\n", text != (char *)0 ? text : "");
        json_free(text);
    }

    printf("STDLIB_MIGRATION_OK %d %d\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
