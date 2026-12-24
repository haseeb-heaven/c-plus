# Raw-C string and object-extent gaps (#382)

`run_suite.py` covers the compiler-visible string termination and object
extent gaps:

- `strncpy(dst, src, n)` where the count fills the whole known destination and
  does not pad a NUL (fixed array or tracked heap extent): rejected with
  `strncpy does not NUL-terminate ...`.
- `memcpy` into a flexible-array member: the destination tail is computed from
  the dynamically allocated size of the containing object minus the member
  offset (declared `sizeof(struct)` is not the allocated extent). A copy larger
  than that tail is rejected; a copy into an object whose dynamic extent is
  unknown is UNKNOWN and rejected in STRICT.
- Struct assignment of a type with a flexible-array member copies only the
  fixed part; reported because trailing storage is dropped.
- Signed/unsigned relational comparison where the signed operand is provably
  negative (a variable initialized negative or a negative constant) and is
  converted to an unsigned type: rejected with `signed/unsigned comparison`.

Positive controls cover padded `strncpy`, an explicit terminator after a
short copy, a flexible-array copy that fits the dynamic allocation, and a
non-negative signed/unsigned comparison.

Limits: a non-literal, non-constant copy count is not analysed statically;
signed/unsigned diagnostics are limited to provably negative operands to avoid
rejecting the common `int i < size_t n` loop idiom; flexible-array indexing
through a parameter without a known allocation extent remains UNKNOWN.
