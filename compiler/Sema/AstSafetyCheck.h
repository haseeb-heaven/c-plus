#ifndef CPLUS_ASTSAFETYCHECK_H
#define CPLUS_ASTSAFETYCHECK_H

#include "Diagnostics.h"

#include <map>
#include <set>
#include <string>
#include <vector>

namespace cplus {

/// Run semantic safety checks on already-lowered C using Clang's AST.
/// Diagnostics are mapped back to the original source via #line directives.
/// `siblingFrees` maps an externally visible function defined in ANOTHER input
/// of the same compiler invocation to the parameter slots it releases outright.
/// The driver derives it from the sibling source, so a free that happens in a
/// different translation unit still releases the caller's pointer.
void checkAstSafety(
    const std::string &loweredC, const std::string &filename,
    const std::vector<std::string> &backendArgs, DiagnosticEngine &diags,
    bool strict = false,
    const std::map<std::string, std::set<int>> &siblingFrees = {});

} // namespace cplus

#endif
