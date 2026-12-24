#ifndef CPLUS_PROVENANCE_ANALYSIS_H
#define CPLUS_PROVENANCE_ANALYSIS_H

#include "Diagnostics.h"

#include <clang/AST/ASTContext.h>

#include <map>
#include <set>
#include <string>

namespace cplus {

/// Flow-sensitive pointer provenance pass (#377): tracks the origin of every
/// pointer (allocation site, parameter, stack object, global, or UNKNOWN
/// external/integer-derived) through assignments, casts, arguments, returns,
/// pointer arithmetic, unions/fields and integer round-trips. Reports stale
/// pointers after a release (including aliases invalidated by that release),
/// invalid reassignment of an owned pointer, release of a non-heap pointer,
/// and local-address escapes. Unknown provenance is reported as a Note so it
/// is never mistaken for "known safe". It only reads the AST: no C pointer
/// representation or ABI is changed.
/// `userFrees` carries the same-TU effect summary (function -> parameter slots
/// that the function releases), so STRICT can fail closed when an unknown
/// pointer is passed to a helper that transfers its ownership.
void runProvenanceAnalysis(
    clang::ASTContext &ctx, const std::string &filename,
    DiagnosticEngine &diags, bool strict,
    const std::map<std::string, std::set<int>> &userFrees);

} // namespace cplus

#endif
