# C+ specification conformance suite

This tree tests the *specification* ([docs/spec/cplus-0.3-spec.md](../../docs/spec/cplus-0.3-spec.md)),
not the implementation's incidental behaviour. It is laid out one directory per
specification section, so a reader can move from a normative claim (`BND-3`,
`RES-2`, …) to the case that exercises it.

```
tests/spec_conformance/
  run_spec_conformance.sh        runner: prints section-by-section results
  sections/<NN-name>/
    pass/*.c, *.cp               MUST compile (and run, if .expected/.stdin exist)
    fail/*.c, .cp + *.err        MUST be rejected; .err holds the expected text
    unsupported/*.c, .cp + *.unsupported
                                 recorded as UNSUPPORTED, never omitted
```

## Verdicts

| Verdict | Meaning |
| --- | --- |
| `PASS` | the case produced exactly the specified result |
| `FAIL` | the case produced something else — a specification defect, an implementation defect, or a stale case. Never silently deleted: see below |
| `UNSUPPORTED` | the specification says the construct is not implemented (§17). The case records the implementation's *current* behaviour, and the runner fails if that record drifts |
| `ERROR` | infrastructure: the compiler binary is missing, or the harness input is malformed |

A case may be moved from `fail/` to `unsupported/` only by editing the
specification first: the section's `NIM` rule must name the construct and the
tracking issue. A conformance case that cannot be made to pass is either a
specification correction (the document was wrong) or a filed defect (the
implementation is wrong) — never a deletion.

## Running

```sh
sh tests/spec_conformance/run_spec_conformance.sh          # all sections
sh tests/spec_conformance/run_spec_conformance.sh s09      # one section
CPLUS_BIN=/path/to/c+ sh tests/spec_conformance/run_spec_conformance.sh
```

The runner exits non-zero if any case FAILs. `tests/run_tests.sh` runs it too
when `CPLUS_SPEC_CONFORMANCE=1` is set, so the main suite is unchanged by
default.

## Case conventions

- `.cp` for C+ sources, `.c` for cases that must behave identically as plain C.
- A pass case may ship `<name>.expected` (stdout) and `<name>.stdin`.
- A fail case ships `<name>.err` holding a substring of the diagnostic, usually
  the stable code (for example `[CPLUS-BOUNDS]`).
- Every case opens with a comment naming the requirement ids it covers, e.g.
  `/* spec: RES-2, RES-4 */`.
