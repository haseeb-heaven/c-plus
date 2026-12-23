/* Issue #298: an explicit (full) specialisation supplies a body for one exact
 * argument list; the lowering has no specialisation machinery, so it is named. */
template <typename T>
struct Box {
    T value;
};

template <>
struct Box<int> {
    int value;
};

int main(void) {
    Box<int> box;
    box.value = 1;
    return 0;
}
