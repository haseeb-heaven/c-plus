#include "Sema/StlTemplateLowering.h"

#include "Sema/CPlusLexer.h"
#include "Diagnostics.h"

#include <algorithm>
#include <cctype>
#include <set>
#include <sstream>

namespace cplus {
namespace {

bool trivia(const Token &token) {
  return token.kind == TokKind::Whitespace || token.kind == TokKind::Comment;
}

size_t next(const std::vector<Token> &tokens, size_t index) {
  while (index < tokens.size() && trivia(tokens[index])) ++index;
  return index;
}

bool punct(const std::vector<Token> &tokens, size_t index, const char *text) {
  return index < tokens.size() && tokens[index].kind == TokKind::Punct &&
         tokens[index].text == text;
}

std::string spelling(const std::vector<Token> &tokens, size_t begin, size_t end) {
  std::string out;
  for (size_t i = begin; i < end; ++i) {
    if (trivia(tokens[i])) continue;
    if (!out.empty()) out += ' ';
    out += tokens[i].text;
  }
  return out;
}

std::string identifier(const std::string &text) {
  std::string out;
  for (unsigned char c : text)
    out += std::isalnum(c) ? static_cast<char>(c) : '_';
  return out;
}

bool stlTemplateName(const std::string &name) {
  static const std::set<std::string> names = {
      "vector", "string", "map", "array", "deque", "list", "forward_list",
      "inplace_vector", "bit_vector", "set", "multiset", "unordered_set",
      "unordered_map", "stack", "queue", "priority_queue", "btree_set",
      "flat_set", "flat_multiset", "flat_map", "flat_multimap", "hive",
      "span", "string_view", "swiss_map", "hash_map"};
  return names.count(name) != 0;
}

void splitNestedTemplateClosers(std::vector<Token> &tokens) {
  std::vector<Token> output;
  int depth = 0;
  for (size_t i = 0; i < tokens.size(); ++i) {
    const Token &token = tokens[i];
    if (token.kind == TokKind::Identifier &&
        stlTemplateName(token.text) &&
        punct(tokens, next(tokens, i + 1), "<"))
      ++depth;
    if (token.kind == TokKind::Punct && token.text == ">>" && depth >= 2) {
      Token first = token;
      Token second = token;
      first.text = ">";
      second.text = ">";
      ++second.offset;
      ++second.column;
      output.push_back(first);
      output.push_back(second);
      depth -= 2;
      continue;
    }
    if (token.kind == TokKind::Punct && token.text == ">" && depth > 0)
      --depth;
    output.push_back(token);
  }
  tokens.swap(output);
}

std::string renderType(const std::vector<Token> &tokens, size_t begin, size_t end,
                       std::vector<std::string> &generated,
                       const std::string &filename, DiagnosticEngine &diags,
                       const Token &site);

std::string renderVector(const std::vector<Token> &tokens, size_t begin, size_t end,
                         std::vector<std::string> &generated,
                         const std::string &filename, DiagnosticEngine &diags,
                         const Token &site) {
  size_t depth = 0;
  std::vector<size_t> commas;
  for (size_t i = begin; i < end; ++i) {
    if (punct(tokens, i, "<")) ++depth;
    else if (punct(tokens, i, ">")) --depth;
    else if (punct(tokens, i, ",") && depth == 0) commas.push_back(i);
  }
  if (commas.size() > 1) {
    diags.error("std::vector requires an element type and at most one memory policy",
                filename, site.line, site.column);
    return {};
  }
  size_t elementEnd = commas.empty() ? end : commas[0];
  std::string element = renderType(tokens, begin, elementEnd, generated, filename,
                                   diags, site);
  std::string policy = commas.empty() ? "data_stack" :
                       spelling(tokens, commas[0] + 1, end);
  if (policy != "arena" && policy != "stack" && policy != "data_stack" &&
      policy != "scope") {
    diags.error("unknown STL memory policy '" + policy + "'", filename, site.line,
                site.column);
    return {};
  }
  if (element.rfind("__cplus_stl_", 0) == 0) {
    diags.error("nested owning STL values are not supported in std::vector",
                filename, site.line, site.column);
    return {};
  }
  std::string tag = "__cplus_stl_vector_" + identifier(element + "_" + policy);
  std::string code =
      "CPLUS_STL_VECTOR_DEFINE(" + element + ", " + tag + ", " + policy + ")\n"
      "class " + tag + " {\n"
      "  " + tag + "_state *data;\n"
      "  " + tag + "() { this->data = " + tag + "_create(); }\n"
      "  size_t size(void) { return " + tag + "_size(this->data); }\n"
      "  size_t len(void) { return " + tag + "_size(this->data); }\n"
      "  int empty(void) { return " + tag + "_size(this->data) == 0u; }\n"
      "  int is_empty(void) { return " + tag + "_size(this->data) == 0u; }\n"
      "  int is_full(void) { return 0; }\n"
      "  int push_back(" + element + " value) { return " + tag + "_push(this->data, value); }\n"
      "  int push(" + element + " value) { return " + tag + "_push(this->data, value); }\n"
      "  int add(" + element + " value) { return " + tag + "_push(this->data, value); }\n"
      "  " + element + " pop_back(void) { return " + tag + "_pop(this->data); }\n"
      "  " + element + " pop(void) { return " + tag + "_pop(this->data); }\n"
      "  " + element + " at(size_t index) { return " + tag + "_at(this->data, index); }\n"
      "  " + element + " get(size_t index) { return " + tag + "_at(this->data, index); }\n"
      "  void set(size_t index, " + element + " value) { " + tag + "_set(this->data, index, value); }\n"
      "  " + element + " first(void) { return " + tag + "_at(this->data, 0u); }\n"
      "  " + element + " last(void) { return " + tag + "_at(this->data, " + tag + "_size(this->data) - 1u); }\n"
      "  " + element + " front(void) { return " + tag + "_at(this->data, 0u); }\n"
      "  " + element + " back(void) { return " + tag + "_at(this->data, " + tag + "_size(this->data) - 1u); }\n"
      "  " + element + " peek(void) { return " + tag + "_at(this->data, 0u); }\n"
      "  int insert(size_t index, " + element + " value) { return " + tag + "_insert(this->data, index, value); }\n"
      "  int erase(size_t index) { return " + tag + "_erase(this->data, index); }\n"
      "  int remove(" + element + " value) { return " + tag + "_remove(this->data, value); }\n"
      "  int contains(" + element + " value) { return " + tag + "_contains(this->data, value); }\n"
      "  long find(" + element + " value) { return " + tag + "_find(this->data, value); }\n"
      "  void clear(void) { " + tag + "_clear(this->data); }\n"
      "  void drop(void) { " + tag + "_release(this->data); this->data = (" + tag + "_state*)0; }\n"
      "};\n";
  for (size_t pos = 0; (pos = code.find(tag + "_", pos)) != std::string::npos;) {
    code.replace(pos, tag.size() + 1, tag + "_rt_");
    pos += tag.size() + 4;
  }
  size_t state = 0;
  while ((state = code.find(tag + "_rt_state", state)) != std::string::npos)
    code.erase(state + tag.size() + 1, 3);
  size_t node = 0;
  while ((node = code.find(tag + "_rt_node", node)) != std::string::npos)
    code.erase(node + tag.size() + 1, 3);
  if (std::find(generated.begin(), generated.end(), code) == generated.end())
    generated.push_back(std::move(code));
  return tag;
}

std::string policyName(const std::vector<Token> &tokens, size_t begin, size_t end,
                       const std::string &filename, DiagnosticEngine &diags,
                       const Token &site) {
  std::string policy = begin >= end ? "data_stack" : spelling(tokens, begin, end);
  if (policy != "arena" && policy != "stack" && policy != "data_stack" &&
      policy != "scope") {
    diags.error("unknown STL memory policy '" + policy + "'", filename, site.line,
                site.column);
    return {};
  }
  return policy;
}

