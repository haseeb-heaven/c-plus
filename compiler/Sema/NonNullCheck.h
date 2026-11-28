#ifndef CPLUS_NONNULLCHECK_H
#define CPLUS_NONNULLCHECK_H
#include "Diagnostics.h"
#include <string>
namespace cplus {
void checkNonNullAssignments(const std::string &source, DiagnosticEngine &diags,
                             const std::string &filename);
} // namespace cplus
#endif
