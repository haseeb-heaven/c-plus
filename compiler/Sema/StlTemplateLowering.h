#ifndef CPLUS_STL_TEMPLATE_LOWERING_H
#define CPLUS_STL_TEMPLATE_LOWERING_H

#include <string>
#include <vector>

namespace cplus {

class DiagnosticEngine;
struct Token;

bool lowerStlTemplates(std::vector<Token> &tokens, DiagnosticEngine &diags,
                       const std::string &filename,
                       bool allowBareString = true);
bool usesStlTemplates(const std::string &source);

} // namespace cplus

#endif
