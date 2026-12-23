# C+ Language Specification

**Version 0.3.3 · status: normative for the shipped implementation, alpha quality**

This document defines the C+ language: which programs a conforming C+ compiler
must accept, which it must reject, and what the accepted programs must do. It is
written against the shipped implementation of `c+` 0.3.3-alpha and cites the
source location and the test that enforce each normative claim. Anything the
implementation does not do is stated as *not implemented* (§17), never as a
guarantee.

- **Specification version:** 0.3.3 (`0.3.x` series), matching `kLanguageVersion`
  in [compiler/LangFeatures.h:67](../../compiler/LangFeatures.h#L67).
- **Conformance suite:** [tests/spec_conformance](../../tests/spec_conformance/README.md),
  one directory per section of this document.
- **Scope of a normative claim:** every `MUST`/`MUST NOT`/`SHOULD` statement
  carries a bracketed requirement id (for example `BND-3`) and the enforcement
  that makes it observable — a diagnostic code, a compiler source location, or a
  conformance case. A claim whose enforcement cell reads *not enforced* is not a
  guarantee and is repeated in §17.
- **Change control:** the specification follows the implementation. A claim is
  added only after the implementation demonstrates it; where the two disagree
  the implementation wins and the disagreement is recorded in §18 with the issue
  number that tracks it.

## 1. Scope, terms and conformance

### 1.1 What C+ is

C+ is C17 with a small, closed set of additions: deterministic destruction of
resource types, lightweight classes with methods, managed heap allocation,
explicit ownership transfer, contextual nullability and bounds diagnostics, and
a checked runtime. It is not a new parser or code generator: the compiler lowers
the C+ surface to plain C and hands that C to the host Clang driver, which
performs preprocessing, type checking, optimization and code generation
([compiler/Sema/CPlusRewriter.cpp:1-18](../../compiler/Sema/CPlusRewriter.cpp#L1),
[CMakeLists.txt:18-27](../../CMakeLists.txt#L18)).

**GEN-1.** A C+ implementation MUST NOT change the meaning of a valid C17
program that uses none of the syntax in §3.4, except where the program violates
a rule in §4–§10, which is then reported by the diagnostics in §15.
*Enforcement:* `tests/spec_conformance/sections/s02-translation-units/pass/tu_plain_c.c`,
`tests/spec_conformance/sections/s02-translation-units/pass/tu_plain_cp.cp`;
whole C17 corpus in `tests/cases/` and `tests/native/`.

**GEN-2.** The memory layout of standard C objects MUST be unchanged:
`sizeof`/`alignof` of scalar types, pointers and standard structs are exactly
those of the host C ABI; `T *` remains one pointer. C+ metadata lives out of band
(compiler analysis, side tables, `/*cplus$own:…*/` annotations in the lowered
text), never in the object representation.
*Enforcement:* `tests/spec_conformance/sections/s02-translation-units/pass/tu_abi_layout.c`,
`tests/cplus_stl/run_abi_compat.sh`, [docs/abi/STRICT_C_ABI_BOUNDARY.md](../abi/STRICT_C_ABI_BOUNDARY.md).

### 1.2 Conformance terms

**GEN-3.** The words MUST, MUST NOT, SHOULD, SHOULD NOT and MAY are used in the
sense of RFC 2119. A *conforming program* is one this document accepts; a
*conforming implementation* accepts the programs this document accepts and
rejects, with the diagnostic this document names, the programs it rejects.

**GEN-4.** ISO C17 semantics are inherited by reference and not restated. Where
this document is silent, the behaviour — including undefined behaviour — is
whatever ISO/IEC 9899:2018 and the host implementation give. "Defined by C+" is
never claimed for a construct that only ISO C defines.

**GEN-5.** A C+ implementation that reports `C+ <version>` at `-–version` claims
conformance to the specification of the same version. The conformance suite in
`tests/spec_conformance/` is versioned with the document and is the machine
checkable statement of that claim.

### 1.3 What a clean check does not mean

**GEN-6.** C+ analysis is static and deliberately incomplete. A program that
produces no diagnostic MUST NOT be read as *proven memory safe* or *free of
undefined behaviour*; §17 lists the classes of defect that pass today. The
guarantees that do hold are the ones attached to a specific rule and a specific
test in this document.

### 1.4 Document structure

| Section | Prefix | Covers |
| --- | --- | --- |
| 2 | `TU` | translation units, file extensions, preprocessing, `.hp` headers |
| 3 | `DEC` | declarations, types, expressions, contextual keywords |
| 4 | `RES` | resource types and deterministic destruction |
| 5 | `CTL` | scope exit, `defer`, `return`, `break`/`continue`, `goto` |
| 6 | `OWN` | ownership, move, borrowing, lifetime, aliasing |
| 7 | `EXC` | exceptions and cleanup |
| 8 | `NULL` | nullability |
| 9 | `BND` | bounds, including one-past pointer formation |
| 10 | `ARI` | checked arithmetic and integer conversions |
| 11 | `CLS` | classes, methods, constructors, templates |
| 12 | `LIB` | CTL and standard-library integration |
| 13 | `FFI` | the safe C+ / unsafe C boundary |
| 14 | `TGT` | native and WebAssembly targets |
| 15 | `DIA` | diagnostics, modes and the warning policy |
| 16 | `CMP` | C compatibility and feature-gate policy |
| 17 | `NIM` | not implemented, not guaranteed |
| 18 | `DIV` | known divergences between this document and the implementation |

## 2. Translation units, files and preprocessing

### 2.1 Translation unit

**TU-1.** A translation unit is one C17 translation unit whose source has been
lowered by the C+ rewriter. The rewriter copies every byte it does not
recognise, so diagnostics about ordinary C are the host compiler's diagnostics at
the original source positions
([compiler/Sema/CPlusRewriter.cpp:14-16](../../compiler/Sema/CPlusRewriter.cpp#L14)).

**TU-2.** Source files MAY use the extensions `.cp` (C+ source) and `.hp` (C+
header). `.c` and `.h` remain supported and are treated identically, except that
the obvious-null diagnostic is restricted to `.cp`/`.hp` sources
([compiler/Driver/Driver.cpp:60-67](../../compiler/Driver/Driver.cpp#L60),
usage text in [compiler/Main.cpp:77-81](../../compiler/Main.cpp#L77)).

*Enforcement:* `s02-translation-units/pass/tu_plain_c.c` (`.c`),
`pass/tu_plain_cp.cp` (`.cp`).

### 2.2 Preprocessing

**TU-3.** Preprocessing is performed by the host C compiler, not by C+. C+
analysis therefore sees the source after `#include "….hp"` expansion; ordinary
`#include <…>`, macros and conditionals keep their ISO C meaning
([compiler/Driver/Driver.cpp:2060-2120](../../compiler/Driver/Driver.cpp#L2060)).

**TU-4.** A `.hp` header named in `#include "<name>.hp"` MUST be lexed and
lowered as C+ source before the including unit is analysed, and its class and
resource declarations MUST be registered so that method calls, constructor sugar
and destructor naming resolve in the including unit
([compiler/Sema/CPlusRewriter.h:14-25](../../compiler/Sema/CPlusRewriter.h#L14),
[compiler/Driver/Driver.cpp:954-1000](../../compiler/Driver/Driver.cpp#L954)).

*Enforcement:* `s02-translation-units/pass/tu_hp_class.cp` with `tu_class_helper.hp`.

**TU-5.** `.hp` headers are resolved from, in order: the directory of the
including file, the current directory, `$CPLUS_INCLUDE` (except in STRICT), the
shipped C+ include directory, the C+ SDK root, the C+ source root
([compiler/Driver/Driver.cpp:743-770](../../compiler/Driver/Driver.cpp#L743)).
A `.hp` include that cannot be resolved MUST be rejected with
`cannot find C+ header '<name>'`
([compiler/Driver/Driver.cpp:957-961](../../compiler/Driver/Driver.cpp#L957)).

*Enforcement:* `s02-translation-units/fail/tu_missing_hp_include` expects
`cannot find C+ header`.

**TU-6.** In `--strict` mode `$CPLUS_INCLUDE` and the source-root search MUST be
ignored for `.hp` resolution, so that environment variables cannot inject
unanalysed C+ code into a strict build (issue #202)
([compiler/Driver/Driver.cpp:753-766](../../compiler/Driver/Driver.cpp#L753)).

*Enforcement:* not covered by an executable case; the rule is a path-hardening
property of the driver (see §17).

### 2.3 Translation-unit boundaries

**TU-7.** Each translation unit is analysed on its own. C+ state (live owners,
bounds knowledge, class and resource registries) is not carried across
translation units; declarations become known to a unit only through a `.hp`
include, which registers classes, constructors and destructor symbols for it
([compiler/Sema/CPlusRewriter.h:14-25](../../compiler/Sema/CPlusRewriter.h#L14)).
A resource type known only through a separately compiled object is unknown to the
C+ pass and receives no automatic destruction (§17).

*Enforcement:* `s02-translation-units/pass/tu_hp_class.cp` and
`pass/tu_cross_unit_owner.cp` (a header-declared resource is destroyed in the
including unit).

