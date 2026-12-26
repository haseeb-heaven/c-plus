//===- SourceLifetimeCheck.h - C+ token-level lifetime check -----*- C++ -*-===//
//
// A small, dependency-free lifetime check for raw pointers in one function
// body.  It runs in the LLVM-free frontend, which is what the browser and WASM
// build link; the full Clang AST safety analysis (AstSafetyCheck) requires
// Clang libtooling and cannot run there.
//
// Currently detects:
//   * use (dereference, subscript, member access or call argument) of a pointer
//     after free()/cplus_release() in the same function body;
//   * a second release of the same pointer (double free);
//   * one step of alias tracking through plain pointer assignments
//     (`q = p; free(p); *q`).
// Anything flow-sensitive across branches, interprocedural, cross-TU, or
// through casts/integers/arrays is outside this check and stays a documented
// gap of the WASM path.
//
//===----------------------------------------------------------------------===//

#ifndef CPLUS_SOURCELIFETIMECHECK_H
#define CPLUS_SOURCELIFETIMECHECK_H

#include "Diagnostics.h"

#include <string>

namespace cplus {

/// Report same-function use-after-release and double-release in `source`.
void checkSourceLifetimes(const std::string &source, DiagnosticEngine &diags,
                          const std::string &filename);

} // namespace cplus

#endif // CPLUS_SOURCELIFETIMECHECK_H
