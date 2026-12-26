//===- SourceLifetimeCheck.cpp - C+ token-level lifetime check ---*- C++ -*-===//
#include "Sema/SourceLifetimeCheck.h"
#include "Sema/CPlusLexer.h"

#include <map>
#include <set>
#include <string>
#include <vector>

namespace cplus {
namespace {

constexpr size_t kNPos = static_cast<size_t>(-1);

bool isReleaseFn(const std::string &n) {
  return n == "free" || n == "cplus_release" || n == "cplus_free";
}

bool isAllocFn(const std::string &n) {
  return n == "malloc" || n == "calloc" || n == "realloc" ||
         n == "aligned_alloc" || n == "strdup" || n == "strndup" ||
         n == "cplus_alloc" || n == "cplus_realloc";
}

bool isNullWord(const std::string &n) { return n == "NULL" || n == "nullptr"; }

bool startsExpr(const std::string &s) {
  return s == "(" || s == "," || s == ";" || s == "{" || s == "=" ||
         s == "?" || s == ":" || s == "return" || s == "&&" || s == "||" ||
         s == "!" || s == "+" || s == "-" || s == "==" || s == "!=" ||
         s == "<" || s == ">" || s == "<=" || s == ">=" || s == "*" ||
         s == "&" || s == "|" || s == "^" || s == "<<";
}

/// Blank out preprocessor directive lines while keeping every newline, so token
/// line numbers still match the original file.
std::string stripDirectives(const std::string &source) {
  std::string out = source;
  size_t i = 0;
  bool continued = false;
  while (i < out.size()) {
    size_t end = out.find('\n', i);
    if (end == std::string::npos) end = out.size();
    size_t first = i;
    while (first < end && (out[first] == ' ' || out[first] == '\t')) ++first;
    bool directive = continued || (first < end && out[first] == '#');
    continued = false;
    if (directive) {
      continued = end > i && out[end - 1] == '\\';
      for (size_t k = first; k < end; ++k) out[k] = ' ';
    }
    i = end + 1;
  }
  return out;
}

class FunctionLifetimeScan {
public:
  FunctionLifetimeScan(const std::string &source, DiagnosticEngine &diags,
                       const std::string &filename)
      : diags_(diags), filename_(filename) {
    for (const Token &t : lexCPlus(stripDirectives(source)))
      if (t.kind != TokKind::Whitespace && t.kind != TokKind::Comment &&
          t.kind != TokKind::EndOfFile)
        toks_.push_back(t);
  }

  void run() {
    int depth = 0;
    std::vector<Snapshot> stack;
    for (size_t i = 0; i < toks_.size(); ++i) {
      const Token &t = toks_[i];
      if (t.kind == TokKind::Punct && t.text == "{") {
        if (depth >= 1) stack.push_back({st_, groups_, nextGroup_});
        ++depth;
        continue;
      }
      if (t.kind == TokKind::Punct && t.text == "}") {
        if (depth == 1) {
          st_.clear();
          groups_.clear();
          nextGroup_ = 1;
        } else if (depth > 1 && !stack.empty()) {
          st_ = std::move(stack.back().st);
          groups_ = std::move(stack.back().groups);
          nextGroup_ = stack.back().nextGroup;
          stack.pop_back();
        }
        --depth;
        continue;
      }
      if (depth == 0 || t.kind != TokKind::Identifier) continue;

      if (isReleaseFn(t.text) && i + 1 < toks_.size() &&
          toks_[i + 1].text == "(") {
        size_t close = matchParen(i + 1);
        if (close != kNPos) {
          handleRelease(t, i + 2, close);
          i = close;
          continue;
        }
      }
      bool member = i > 0 && (toks_[i - 1].text == "." ||
                              toks_[i - 1].text == "->");
      if (i + 1 < toks_.size() && toks_[i + 1].text == "=" && !member &&
          !unaryStarBefore(i)) {
        handleAssignment(t, i + 2);
        continue;
      }
      if (!isReleased(t.text)) continue;
      std::string callee;
      if (dereferenceForm(i)) {
        report(t.line, t.column,
               "[CPLUS-LIFETIME] use-after-free: dereference of released "
               "pointer '" + t.text + "'",
               "pointer '" + t.text + "' was released here",
               st_[t.text].releaseLine);
      } else if (passingForm(i, callee)) {
        report(t.line, t.column,
               "[CPLUS-LIFETIME] use-after-free: released pointer '" + t.text +
                   "' passed to '" + callee + "'",
               "", 0);
      }
    }
  }

private:
  struct PtrState {
    bool released = false;
    unsigned releaseLine = 0;
    int group = 0;
  };
  struct Snapshot {
    std::map<std::string, PtrState> st;
    std::map<int, std::set<std::string>> groups;
    int nextGroup = 1;
  };

  DiagnosticEngine &diags_;
  std::string filename_;
  std::vector<Token> toks_;
  std::map<std::string, PtrState> st_;
  std::map<int, std::set<std::string>> groups_;
  int nextGroup_ = 1;

  void report(unsigned line, unsigned column, const std::string &msg,
              const std::string &noteMsg, unsigned noteLine) {
    Diag d;
    d.level = DiagLevel::Error;
    d.file = filename_;
    d.line = line;
    d.column = column;
    d.message = msg;
    d.help = "suggested correction: do not use after release; copy the data or "
             "transfer ownership with cplus_move()";
    if (!noteMsg.empty()) {
      Diag note;
      note.level = DiagLevel::Note;
      note.file = filename_;
      note.line = noteLine;
      note.message = noteMsg;
      d.notes.push_back(note);
    }
    diags_.report(std::move(d));
  }

  size_t matchParen(size_t open) const {
    int depth = 0;
    for (size_t i = open; i < toks_.size(); ++i) {
      if (toks_[i].text == "(") ++depth;
      else if (toks_[i].text == ")" && --depth == 0) return i;
    }
    return kNPos;
  }

  bool isReleased(const std::string &name) const {
    auto it = st_.find(name);
    return it != st_.end() && it->second.released;
  }

  void detach(const std::string &name) {
    auto it = st_.find(name);
    if (it == st_.end()) return;
    auto git = groups_.find(it->second.group);
    if (git != groups_.end()) git->second.erase(name);
  }

  void setFresh(const std::string &name) {
    detach(name);
    PtrState s;
    s.group = nextGroup_++;
    st_[name] = s;
    groups_[s.group].insert(name);
  }

  void release(const std::string &name, unsigned line) {
    auto it = st_.find(name);
    if (it == st_.end()) {
      setFresh(name);
      it = st_.find(name);
    }
    int gid = it->second.group;
    for (const std::string &member : groups_[gid]) {
      auto mit = st_.find(member);
      if (mit != st_.end()) {
        mit->second.released = true;
        mit->second.releaseLine = line;
      }
    }
  }

  void handleRelease(const Token &call, size_t argBegin, size_t close) {
    if (close <= argBegin || toks_[close - 1].kind != TokKind::Identifier)
      return;
    if (close - 1 > argBegin) {
      const std::string &prev = toks_[close - 2].text;
      if (prev != "(" && prev != "*" && prev != ")") return;
    }
    const std::string &name = toks_[close - 1].text;
    if (isReleased(name)) {
      report(call.line, call.column,
             "[CPLUS-LIFETIME] double free: pointer '" + name +
                 "' is released twice",
             "pointer '" + name + "' was first released here",
             st_[name].releaseLine);
      return;
    }
    release(name, call.line);
  }

  void handleAssignment(const Token &lhs, size_t rhsBegin) {
    if (rhsBegin >= toks_.size()) return;
    const Token &r = toks_[rhsBegin];
    if (r.kind == TokKind::Identifier && isAllocFn(r.text)) {
      setFresh(lhs.text);
      return;
    }
    if ((r.kind == TokKind::Identifier && isNullWord(r.text)) ||
        (r.kind == TokKind::Number && r.text == "0")) {
      setFresh(lhs.text);
      return;
    }
    if (r.kind == TokKind::Identifier && rhsBegin + 1 < toks_.size() &&
        (toks_[rhsBegin + 1].text == ";" || toks_[rhsBegin + 1].text == "," ||
         toks_[rhsBegin + 1].text == ")" || toks_[rhsBegin + 1].text == "]")) {
      detach(lhs.text);
      auto src = st_.find(r.text);
      if (src == st_.end()) {
        setFresh(lhs.text);
        return;
      }
      st_[lhs.text] = src->second;
      groups_[src->second.group].insert(lhs.text);
      return;
    }
    setFresh(lhs.text);
  }

  /// `sizeof` does not evaluate its operand, so a released pointer inside it
  /// is not a use.
  bool insideSizeof(size_t idx) const {
    if (idx > 0 && toks_[idx - 1].text == "sizeof") return true;
    int depth = 0;
    for (size_t j = idx; j-- > 0;) {
      const std::string &s = toks_[j].text;
      if (s == ")") {
        ++depth;
      } else if (s == "(") {
        if (depth == 0) {
          if (j > 0 && toks_[j - 1].text == "sizeof") return true;
        } else {
          --depth;
        }
      } else if (depth == 0 && (s == ";" || s == "{" || s == "}")) {
        return false;
      }
    }
    return false;
  }

  bool unaryStarBefore(size_t idx) const {
    if (idx == 0 || toks_[idx - 1].text != "*") return false;
    if (idx == 1) return true;
    const Token &before = toks_[idx - 2];
    if (before.kind == TokKind::Identifier || before.kind == TokKind::Punct)
      return startsExpr(before.text);
    return false;
  }

  bool dereferenceForm(size_t idx) const {
    if (insideSizeof(idx)) return false;
    if (idx + 1 < toks_.size()) {
      const std::string &n = toks_[idx + 1].text;
      if (n == "->" || n == "[") return true;
    }
    return unaryStarBefore(idx);
  }

  bool passingForm(size_t idx, std::string &callee) const {
    if (idx == 0 || insideSizeof(idx)) return false;
    const std::string &prev = toks_[idx - 1].text;
    if (prev != "(" && prev != ",") return false;
    int depth = 0;
    for (size_t j = idx; j-- > 0;) {
      const std::string &s = toks_[j].text;
      if (s == ")") {
        ++depth;
      } else if (s == "(") {
        if (depth == 0) {
          if (j == 0 || toks_[j - 1].kind != TokKind::Identifier) return false;
          const std::string &fn = toks_[j - 1].text;
          if (isReleaseFn(fn) || fn == "sizeof") return false;
          callee = fn;
          return true;
        }
        --depth;
      } else if (depth == 0 && (s == ";" || s == "{" || s == "}")) {
        return false;
      }
    }
    return false;
  }
};

} // namespace

void checkSourceLifetimes(const std::string &source, DiagnosticEngine &diags,
                          const std::string &filename) {
  FunctionLifetimeScan scan(source, diags, filename);
  scan.run();
}

} // namespace cplus
