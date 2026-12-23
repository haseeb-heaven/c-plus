/* Issue #298: a template template parameter would need a parameter that is
 * itself a template, which the lowering does not carry. */
template <template <typename> class Holder>
struct Box {
    int value;
};

int main(void) {
    Box<int> box;
    box.value = 1;
    return 0;
}
