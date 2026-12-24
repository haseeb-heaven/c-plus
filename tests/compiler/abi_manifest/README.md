# Cross-TU interface manifests and ABI mismatch detection (#385)

`run_suite.py` builds a library TU with `c+ build -c`, which writes a
versioned, line-oriented manifest beside the object:

```
<object>.cplus-interface
```

The manifest records target triple/data model/compiler ABI, then one `sym`
line per externally visible function or variable with a canonical signature
(function return/parameter types, variadic status, calling convention; struct
and union layout `size/align/fields@offset` for by-value use; enum underlying
size). During a Safe build/check/link the driver compares the manifests of all
source inputs and object inputs, reporting:

`[CPLUS-ABI] declaration mismatch for symbol '<name>': '<sig>' in '<a>' vs '<sig>' in '<b>'`

and target/data-model or compiler-ABI mismatches.

Cases covered: return type mismatch, parameter type mismatch, invalid arity,
variadic vs non-variadic, struct layout mismatch, matching header-shared
declarations that build and run.

## Legacy objects without a manifest

An object input with no manifest is UNKNOWN: STRICT rejects the build with
`[CPLUS-ABI] UNKNOWN: object ... has no C+ interface manifest`, while non-STRICT
prints a UNKNOWN note. Set `CPLUS_TRUSTED_ABI_OBJECTS` to a comma-separated
list of paths/basenames to explicitly trust legacy objects. Unprototyped C
declarations (`int f();`) are treated as compatible wildcards, matching C's
rules.
