# Data-race regression suite

Run:

```sh
CPLUS_BIN=$PWD/build/c+ python3 tests/compiler/data_race/run_suite.py
```

Seven unsafe cases must be rejected by STRICT with the asserted diagnostic;
eight paired safe cases must be accepted. The suite covers transitive global
writes through helper functions, missing unlocks, early returns while a mutex
is held, lock-order inversion, and the corresponding correctly synchronised,
atomic and consistently nested controls.

Issue #252 safe-concurrency additions (three paired sets, six cases, compile-time only):
volatile direct global writes (data-race prevention) versus an atomic
`atomic_fetch_add` counter (atomic operations); a shared owner released by two
workers versus per-worker `cplus_alloc`/`cplus_release` ownership (thread-safe
ownership); a stack scratch buffer handed to a worker versus a worker-local
bump stack whose backing store is allocated per worker with the uintptr_t
opaque-hand-off pattern (worker-local data stacks). The real thread-local
`goose_stack`/`goose_scope` runtime behaviour is covered by
`tests/compiler/issue252_datastack/` (build-and-run, not STRICT check); it is
not duplicated here. Direct global races, shared heap arguments and
fork-in-threads are already covered elsewhere and are deliberately not
duplicated.

TSan is not used by this suite: it is unavailable with the default host clang
on this machine, and the driver's TSan probe reports that explicitly. The
checks here are compile-time AST analysis, not a runtime concurrency service.

Evidence: `results/summary.txt` / `results/summary.json` (exact commands, exit
codes, stdout, stderr; hard timeouts, no skips).
