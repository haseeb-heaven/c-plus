/* Issue #298: a partial specialisation of a class template has no
 * monomorphisation rule, so it is reported by name instead of being rejected
 * as a generic "templates are not supported". */
template <typename T>
struct Box {
    T value;
};

template <typename T>
struct Box<T *> {
    T *value;
};

int main(void) {
    Box<int> box;
    box.value = 1;
    return 0;
}
