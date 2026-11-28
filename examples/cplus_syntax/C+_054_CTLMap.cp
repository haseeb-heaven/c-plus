/* C+ syntax 054: vendored CTL map owned by a C+ class; RAII drop()
 * releases it once, and checked_get() reports a missing key by status.
 * Build: c+ <file> --legacy-c --sanitize=none -Ithird_party/ctl -o /tmp/syn
 * Expected stdout (exact):
 *   MAP size 2
 *   MAP found key 7 value 70
 *   MAP checked missing 1
 *   MAP dropped 1
 */
#include "cplus/cplus.h"
typedef struct KeyValue {
    int key;
    int value;
} KeyValue;
static int key_value_compare(KeyValue *left, KeyValue *right) {
    return (left->key > right->key) - (left->key < right->key);
}
#define POD
#define NOT_INTEGRAL
#define T KeyValue
#include <ctl/map.h>
class CtlMap {
    map_KeyValue entries;
    int released;
    CtlMap(void) {
        this->entries = map_KeyValue_init(key_value_compare);
        this->released = 0;
    }
    void put(int key, int value) {
        KeyValue row = { key, value };
        map_KeyValue_insert(&this->entries, row);
    }
    int checked_get(int key, int *out_value) {
        KeyValue probe = { key, 0 };
        map_KeyValue_it found = map_KeyValue_find(&this->entries, probe);
        if (map_KeyValue_it_done(&found)) return -1;
        *out_value = found.ref->value;
        return 0;
    }
    size_t size(void) { return map_KeyValue_size(&this->entries); }
    void drop(void) {
        if (this->released) return;
        this->released = 1;
        map_KeyValue_free(&this->entries);
        println("MAP dropped", 1);
    }
};
int main(void) {
    CtlMap scores = CtlMap();
    scores.put(7, 70);
    scores.put(3, 30);
    int found_value = 0; int absent_value = 0;
    scores.checked_get(7, &found_value);
    int absent_status = scores.checked_get(9, &absent_value);
    println("MAP size", scores.size());
    println("MAP found key 7 value", found_value);
    println("MAP checked missing", absent_status == 0 ? 0 : 1);
    return 0;   /* CtlMap.drop() runs at scope exit */
}
