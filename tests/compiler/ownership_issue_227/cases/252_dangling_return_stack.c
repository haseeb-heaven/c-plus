/* Issue #252 dangling reference (negative): address of a local escapes. */
int *bad(void) {
  int local = 1;
  return &local;
}
int main(void) { (void)bad(); return 0; }
