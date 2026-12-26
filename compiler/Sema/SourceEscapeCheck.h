//===- SourceEscapeCheck.h - C+ token-level out-parameter escape --*- C++ -*-===//
//
// A small, dependency-free check for frame-local addresses escaping through an
// out-parameter. It runs in the LLVM-free frontend, which is what the browser
// and WASM build link; the full Clang AST analysis (AstSafetyCheck) cannot run
// there.
//
// Covers direct stores through the parameter (`*out = &local`, `out->p = &local`,
// `arr[0].p = &local`), aliases of the parameter, casts, conditional arms,
// decayed local arrays, `&local.field`, local pointer copies and integer
// round-trips, local struct/union fields and copies, and local array elements
// holding the address (both constant and non-constant indices).
//
// Interprocedural escapes (returning the address from a helper) remain outside
// this token-level pass and stay a documented gap of the WASM path.
//
//===----------------------------------------------------------------------===//

#ifndef CPLUS_SOURCEESCAPECHECK_H
#define CPLUS_SOURCEESCAPECHECK_H

#include "Diagnostics.h"

#include <string>

namespace cplus {

/// Report frame-local addresses escaping through an out-parameter in `source`.
void checkSourceEscapes(const std::string &source, DiagnosticEngine &diags,
                        const std::string &filename);

} // namespace cplus

#endif // CPLUS_SOURCEESCAPECHECK_H
