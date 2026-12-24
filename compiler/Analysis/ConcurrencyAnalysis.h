#ifndef CPLUS_CONCURRENCY_ANALYSIS_H
#define CPLUS_CONCURRENCY_ANALYSIS_H

#include "Diagnostics.h"

#include <clang/AST/ASTContext.h>

#include <string>

namespace cplus {

/// Static concurrency and data-race analysis (#378). Builds on
/// docs/spec/models/data-races.md: tracks mutex locksets inside thread entry
/// functions (including through same-TU callees), reports conflicting access
/// to shared locations when no mutex is held or when two thread functions
/// protect one location with disjoint mutexes, enforces optional thread-safety
/// annotations (CPLUS_THREAD_SAFETY_PATH JSON: guarded_by / requires_lock),
/// and diagnoses invalid atomic memory orders and mixed atomic/non-atomic
/// access. Only proven conflicts are reported as DETECTED; everything else is
/// explicitly NOT ESTABLISHED (documented in the suite README).
void runConcurrencyAnalysis(clang::ASTContext &ctx, const std::string &filename,
                            DiagnosticEngine &diags, bool strict);

} // namespace cplus

#endif
