#ifndef CPLUS_ASTSAFETYCHECK_H
#define CPLUS_ASTSAFETYCHECK_H

#include "Analysis/OwnershipAnalysis.h"
#include "Diagnostics.h"

#include <map>
#include <set>
#include <string>
#include <vector>

namespace cplus {

/// Run semantic safety checks on already-lowered C using Clang's AST.
/// Diagnostics are mapped back to the original source via #line directives.
/// `siblingSummaries` maps an externally visible function defined in another
/// translation unit (a sibling input or a `.o` ownership sidecar) to its
/// ownership effects: released slots, borrowed slots, transferred ownership and
/// allocation-returning behaviour. The caller-side checks consume these at this
/// TU's call sites so cross-file use-after-free, double-free, ownership leaks
/// and invalid transfers are diagnosed.
void checkAstSafety(
    const std::string &loweredC, const std::string &filename,
    const std::vector<std::string> &backendArgs, DiagnosticEngine &diags,
    bool strict = false,
    const std::map<std::string, OwnershipSummary> &siblingSummaries = {});

} // namespace cplus

#endif
