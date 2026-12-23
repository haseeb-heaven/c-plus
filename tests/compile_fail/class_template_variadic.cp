/* Issue #298: a variadic type parameter list cannot be bound by one
 * monomorphisation per declaration. */
template <typename... Ts>
struct Box {
    int value;
};

int main(void) {
    Box<int> box;
    box.value = 1;
    return 0;
}
