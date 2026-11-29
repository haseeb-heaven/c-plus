/* Issue #252 borrow separation (positive): const borrows may overlap. */
int f(const int *a, const int *b) { return *a + *b; }
int main(void) {
  int x = 1, y = 2;
  return f(&x, &y) == 3 ? 0 : 1;
}
