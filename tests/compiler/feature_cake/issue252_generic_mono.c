/* Issue #252 additive: one generic declaration -> three monomorphisations.
 * Exercises the EXISTING #183 lowering: the declaration becomes plain C
 * struct Box_<T> { T *data; size_t len; size_t cap; } plus three static
 * inline helpers.  The printout asserts the concrete layout at run time.
 */
#include <stdio.h>

generic Box<T>;

int main(void) {
  int iv[3] = {10, 20, 30};
  char cv[3] = {'a', 'b', 'c'};
  double dv[3] = {1.5, 2.5, 3.5};
  Box<int> bi;
  Box<char> bc;
  Box<double> bd;
  Box_int_init(&bi); bi.data = iv; bi.len = 3; bi.cap = 3;
  Box_char_init(&bc); bc.data = cv; bc.len = 3; bc.cap = 3;
  Box_double_init(&bd); bd.data = dv; bd.len = 3; bd.cap = 3;
  printf("I=%d C=%c D=%.1f SZ=%d L=%zu\n",
         Box_int_at(&bi, 2), Box_char_at(&bc, 1), Box_double_at(&bd, 0),
         sizeof(Box<int>) == sizeof(int *) + 2 * sizeof(size_t),
         Box_double_len(&bd));
  return 0;
}
