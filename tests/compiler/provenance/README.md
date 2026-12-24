# Pointer aliasing and provenance (#377)

`run_suite.py` exercises the flow-sensitive provenance pass
(`compiler/Analysis/ProvenanceAnalysis.cpp`) over separately compiled C
programs. No C pointer representation or ABI is changed: the pass is static.

## Provenance model

Every pointer carries an origin object: heap allocation site, parameter,
stack object, global, or UNKNOWN (external function result / integer with no
tracked pointer provenance). Aliases share the origin. Tracked through
assignments, casts, arguments, returns, pointer arithmetic, member/array
access and integer round-trips (`(uintptr_t)p` → `(T *)u`).

## Cases and diagnostics

| Case | Expected |
| --- | --- |
| alias invalidated by release | `[CPLUS-PROVENANCE] stale pointer` |
| integer round-trip then release | `stale pointer` |
| write through stale alias | `stale pointer` |
| double release through alias | `double release` |
| overwrite owned pointer without release | `invalid reassignment` |
| release of stack address | `release of non-heap pointer` |
| returning address of local | `local-address escape` |
| external function result | `provenance UNKNOWN` Note |

Safe cases cover a valid integer round-trip, release-then-reassign, pointer
arithmetic aliasing and all build and execute.

## Limits

DETECTED: the table above, for straight-line flow and the tracked forms.
NOT ESTABLISHED: control-flow joins only keep facts that agree on both
branches; branches that release on one path are conservatively treated as
live by this pass (the existing lifetime analysis handles maybe-release).
Pointer fields inside structs/unions and function-pointer returns are UNKNOWN
except via the existing alias machinery; an UNKNOWN provenance is reported as
a Note, never assumed safe.
