/* Issue #298: a non-type parameter is a value, not a type, so there is nothing
 * to substitute into a member type. */
template <int N>
struct Box {
    int value;
};

int main(void) {
    Box<4> box;
    box.value = 1;
    return 0;
}
