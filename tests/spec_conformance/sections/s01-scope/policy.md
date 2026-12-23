# Section 1 has no executable case by design

Section 1 states scope, conformance terms and the ABI guarantee; it defines no
program syntax of its own. The claims that are observable are exercised

- by `s02-translation-units/pass/tu_plain_c.c` and `pass/tu_plain_cp.cp`
  (GEN-1: a C17 program keeps its meaning), and
- by `s02-translation-units/pass/tu_abi_layout.c` together with
  `tests/cplus_stl/run_abi_compat.sh` (GEN-2: the C ABI is unchanged).

GEN-6 ("a clean check is not a safety proof") is a statement about the limits of
the analysis; it is checked by reading section 17, not by a program.
