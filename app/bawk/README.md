# bawk — AWK core in C+

`bawk` is a from-scratch C+ reimplementation of Blood's `bawk 0.1.3` CLI.
It aims to reproduce Blood's observable behavior (stdout bytes, exit codes
and error wording) for the supported subset and to exercise C+'s ownership
and cleanup model instead of wrapping C code.

## Build

```sh
./build/c+ build app/bawk/bawk.cp --release --default --no-werror \
    --sanitize=none -I. -o build/app/bawk-rel
```

## Test and measure

```sh
python3 app/tests/bawk_test.py
BAWK_BIN=$PWD/build/app/bawk-rel \
BAWK_BLOOD=~/.capy/work/blood-bin/bawk-0.1.3/bawk \
    python3 app/tests/bawk_differential.py
python3 app/tests/coverage.py --source app/bawk/bawk.cp \
    --test-script app/tests/bawk_test.py --env-var BAWK_BIN --scope app/bawk
```

Benchmark against the CLI baseline harness (`benchmarks/cli/measure.py`):

```sh
cd benchmarks/cli
python3 measure.py --binary /abs/path/to/build/app/bawk-rel --tool bawk \
    --repeats 11 --corpus out/corpus --expect expected.json --label "c+ bawk"
```

## Supported surface

- Options: `-F sep` (escape decoding, tab shorthand, regex separator),
  `-v name=value` (escape decoding), `-f file` (repeatable), `--`,
  `--posix` (for `-F t`), `-safe`/`--safe`/`--sandbox` (accepted no-ops),
  `-h`/`--help`, `-V`/`--version`/`-version`.
- Program structure: `BEGIN`/`END` blocks, pattern-action rules, bare
  patterns (default print), bare actions, and `/start/,/end/` range
  patterns with per-rule range state.
- Records and fields: default whitespace splitting, `FS`/`OFS`/`ORS`,
  `$0`/`$n`/`$(expr)`, `NF` mutation, `NR`/`FNR`/`FILENAME`, multiple
  input files and explicit `-` for standard input.
- Statements: `print`, `printf` (flags, width, precision, numeric/string/
  char conversions), expression statements, blocks, `if`/`else`,
  `while`, `for (init; cond; step)`, `break`, `continue`, `next`, `exit`.
- Expressions: numbers, strings with awk escapes, regex literals,
  variables, fields, assignment and compound assignment, `++`/`--`,
  arithmetic, comparisons, `!`, `&&`/`||`, ternary, string concatenation,
  `~`/`!~`, and awk string/number comparison rules.
- Builtins: `length`, `substr`, `index`, `toupper`, `tolower`, `int`,
  `sqrt`.
- Error handling: Blood-style diagnostics and exit code 2 for bad
  options, missing files, division by zero, invalid field access,
  printf argument errors and syntax errors.

## Not implemented

User-defined functions, arrays and `for (k in a)`/`delete`, `getline`,
`nextfile`, output redirection and pipes, `sprintf`, `sub`/`gsub`,
`match`, `split`, `system`, `close`, `fflush`, command-line variable
assignments after the program text, `ARGV`/`ARGC`/`ENVIRON`, and
bitwise/extension builtins.

Regex syntax-error text comes from the platform libc `regcomp` wording
and therefore differs from Blood's built-in regex engine; behavior and
exit codes match.

## C+ features exercised

- Multiple `.hp` modules with include guards, pulled in by one `.cp` entry
  point.
- Class-based resource owners (`BwArena`, `BwRegexPool`, `BwOut`,
  `BwRecord`, `BwVars`, `BwReader`, `BwBuf`, `BwStrList`) with
  constructors and `drop()` methods lowered for early-return cleanup.
- Managed `string` values for owned dynamic text.
- Explicit C interop for `FILE*`, `regex_t` and libc parsing/math.
- Verified leak-free on normal, syntax-error, runtime-error, printf and
  field-mutation paths with macOS `leaks --atExit`.
