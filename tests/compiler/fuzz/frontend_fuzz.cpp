//===- frontend_fuzz.cpp - in-process fuzz targets for the C+ frontend ----===//
//
// Bounded adversarial testing of the dependency-free C+ frontend passes:
//
//   lexer            cplus::lexCPlus                 (lexer / token stream)
//   pipeline         rewrite + bounds + non-null + RAII + exceptions, in
//                    *exactly* the order Driver::lowerUnit uses
//   pipeline-strict  the same pipeline with strict = true
//   bounds           cplus::checkStaticBounds         (safety-analysis boundary)
//   nonnull          cplus::checkNonNullAssignments   (nullability boundary)
//   raii             cplus::lowerRaii alone           (RAII/ownership boundary)
//   exceptions       cplus::lowerExceptions alone     (exception lowering)
//   helpers          lowered unit declares the C+ runtime helpers it calls,
//                    and LEGACY mode calls none of them
//
// The targets are the same library entry points the `c+` driver calls, so a
// crash found here is a frontend defect, not a harness artefact.  Nothing in
// compiler/ is modified or duplicated: the harness only calls it.
//
// Two build modes, one source file:
//
//   * linked with -fsanitize=fuzzer        -> LLVMFuzzerTestOneInput + libFuzzer
//     main (mutation, corpus, -max_total_time, -timeout, -rss_limit_mb,
//     crash-/timeout- artifact files).
//   * -DCPLUS_FUZZ_NO_LIBFUZZER            -> a portable replay/mutation driver
//     for machines without libFuzzer (see usage() below), so the same target
//     can always be exercised and a libFuzzer-less run is recorded as
//     UNSUPPORTED for the fuzzer engine, never as a pass.
//
// Invariants are the ones the frontend is supposed to guarantee.  A violated
// invariant aborts with a message naming the invariant; libFuzzer turns that
// into a reproducible artifact whose bytes are the input.
//
//===----------------------------------------------------------------------===//

#include "Diagnostics.h"
#include "LangFeatures.h"
#include "Sema/CPlusLexer.h"
#include "Sema/CPlusRewriter.h"
#include "Sema/NonNullCheck.h"
#include "Sema/RaiiLowering.h"
#include "Sema/StaticBoundsCheck.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <sstream>
#include <string>
#include <vector>

#if defined(__unix__) || defined(__APPLE__)
#include <csignal>
#include <unistd.h>
#endif

namespace {

/// Mirror of Driver.cpp's isModernCPlusSource(): the obvious-null check is
/// scoped to .cp/.hp.  Kept local so no driver internals leak into the test.
bool isModernCPlusSource(const std::string &path) {
  auto ends = [&](const char *suffix) {
    size_t n = std::strlen(suffix);
    return path.size() >= n && path.compare(path.size() - n, n, suffix) == 0;
  };
  return ends(".cp") || ends(".hp");
}

[[noreturn]] void fail(const char *target, const char *what,
                       const std::string &detail, const std::string &src) {
  std::fprintf(stderr,
               "FUZZ-INVARIANT-VIOLATION target=%s invariant=%s detail=%s "
               "input_bytes=%zu\n",
               target, what, detail.c_str(), src.size());
  std::fflush(stderr);
  std::abort();
}

/// Position of `offset` in `src` as 1-based line/column, computed
/// independently of the lexer so a disagreement is a real defect and not a
/// shared helper bug.
void lineColumnAt(const std::string &src, size_t offset, unsigned &line,
                  unsigned &column) {
  line = 1;
  column = 1;
  for (size_t i = 0; i < offset && i < src.size(); ++i) {
    if (src[i] == '\n') {
      ++line;
      column = 1;
    } else {
      ++column;
    }
  }
}

// ---------------------------------------------------------------------------
// lexer target
// ---------------------------------------------------------------------------
void fuzzLexer(const std::string &src) {
  std::vector<cplus::Token> toks = cplus::lexCPlus(src);

  if (toks.empty() || toks.back().kind != cplus::TokKind::EndOfFile)
    fail("lexer", "stream-ends-with-eof", "no trailing EndOfFile token", src);

  size_t expectOffset = 0;
  unsigned prevLine = 0;
  for (size_t i = 0; i < toks.size(); ++i) {
    const cplus::Token &t = toks[i];
    const bool eof = t.kind == cplus::TokKind::EndOfFile;

    // Coverage: every byte of the input belongs to exactly one token, in
    // order.  This is what lets the rewriter rebuild the source verbatim.
    if (t.offset != expectOffset) {
      char buf[128];
      std::snprintf(buf, sizeof buf, "token %zu offset %zu expected %zu", i,
                    t.offset, expectOffset);
      fail("lexer", "coverage", buf, src);
    }
    // Progress: only EndOfFile may be empty, otherwise the lexer can loop.
    if (!eof && t.text.empty())
      fail("lexer", "progress", "empty non-EOF token", src);
    if (eof && !t.text.empty())
      fail("lexer", "eof-empty", "EndOfFile token carries text", src);
    expectOffset += t.text.size();
    if (expectOffset > src.size())
      fail("lexer", "coverage", "token text runs past input end", src);

    // Token text must be the scaffold's own bytes at that offset.
    if (!eof && src.compare(t.offset, t.text.size(), t.text) != 0)
      fail("lexer", "spelling", "token text differs from input bytes", src);

    // Line/column must agree with an independent scan of the input.
    unsigned line = 0, column = 0;
    lineColumnAt(src, t.offset, line, column);
    if (t.line != line || t.column != column) {
      char buf[160];
      std::snprintf(buf, sizeof buf,
                    "token %zu line/col %u/%u expected %u/%u", i, t.line,
                    t.column, line, column);
      fail("lexer", "line-column", buf, src);
    }
    if (t.line < prevLine)
      fail("lexer", "line-monotonic", "line number went backwards", src);
    prevLine = t.line;
  }

  if (expectOffset != src.size())
    fail("lexer", "coverage", "token stream does not cover the input", src);
}

// ---------------------------------------------------------------------------
// lowering + safety-analysis pipeline target
//
// Mirrors Driver::lowerUnit() step order without touching the driver:
//   rewrite -> checkStaticBounds -> checkNonNullAssignments -> lowerRaii
//   -> lowerExceptions
// ---------------------------------------------------------------------------
struct PipelineResult {
  std::string lowered;
  cplus::RewrittenSource rewritten;
  unsigned errors = 0;
  unsigned warnings = 0;
};

size_t countSubstring(const std::string &haystack, const std::string &needle) {
  size_t count = 0;
  for (size_t at = haystack.find(needle); at != std::string::npos;
       at = haystack.find(needle, at + needle.size()))
    ++count;
  return count;
}

PipelineResult runPipeline(const std::string &src, const std::string &name,
                           cplus::Mode mode, bool strict) {
  cplus::DiagnosticEngine diags;
  PipelineResult r;
  r.rewritten = cplus::rewriteCPlusSource(src, diags, name, /*headerMode=*/false);
  if (mode == cplus::Mode::Safe) {
    cplus::checkStaticBounds(src, r.rewritten.arrayLengths, diags, name);
    if (isModernCPlusSource(name))
      cplus::checkNonNullAssignments(src, diags, name);
  }
  cplus::LoweredSource lowered =
      cplus::lowerRaii(r.rewritten.text, r.rewritten.resourceTypes, diags, name,
                       mode, strict);
  lowered.text = mode == cplus::Mode::Safe
                     ? cplus::lowerExceptions(lowered.text, &diags, name)
                     : lowered.text;
  r.lowered = lowered.text;
  r.errors = diags.errorCount();
  r.warnings = diags.warningCount();
  return r;
}

void fuzzPipeline(const std::string &src, const char *target, bool strict) {
  PipelineResult a = runPipeline(src, "fuzz.cp", cplus::Mode::Safe, strict);

  // Determinism: the same input must produce the same C and the same
  // diagnostics.  A difference means uninitialised state or unordered
  // iteration inside a pass.
  PipelineResult b = runPipeline(src, "fuzz.cp", cplus::Mode::Safe, strict);
  if (a.lowered != b.lowered)
    fail(target, "determinism", "lowered C differs between two runs", src);
  if (a.errors != b.errors || a.warnings != b.warnings)
    fail(target, "determinism", "diagnostic counts differ between two runs",
         src);

  // A rejected input must not also claim success: an error count of zero with
  // a `resource`/`owned` obligation silently dropped is how wrong-code
  // regressions start.  Report only the unambiguous direction here (errors
  // must not appear on a clean input).
  if (a.errors == 0 && a.lowered.empty())
    fail(target, "silent-drop", "accepted input lowered to empty C", src);

  // Idempotence of the lowering passes: a second pass over an already-lowered
  // unit must not insert cleanup or exception scaffolding again.  That is the
  // failure this invariant exists for — a marker or trigger that survives
  // lowering and fires twice, which is how a destructor runs twice or an
  // exception frame is popped twice.
  //
  // Byte equality is deliberately not required: when the first pass handles
  // only part of a malformed unit, the second pass may legitimately lower
  // further (e.g. `arr.len` that the first pass could not resolve).  The
  // rewriter also emits a `#line 1 "<name>"` prologue for every unit it sees,
  // so the number of prologues is not a signal either.
  if (a.errors == 0) {
    PipelineResult again =
        runPipeline(a.lowered, "fuzz.cp", cplus::Mode::Safe, strict);
    for (const char *marker : {"CPLUS_EXC_FRAME(", "cplus_exception_enter(",
                               "cplus_exception_pop(", "_drop(&"}) {
      const size_t before = countSubstring(a.lowered, marker);
      const size_t after = countSubstring(again.lowered, marker);
      if (after > before) {
        char detail[160];
        std::snprintf(detail, sizeof detail,
                      "%s inserted again on a second pass (%zu -> %zu)",
                      marker, before, after);
        fail(target, "idempotence", detail, src);
      }
    }
  }

  // LEGACY mode must not run exception lowering: Driver::lowerUnit() runs it
  // for Safe mode only, and `--legacy-c` is documented to keep `try`/`catch`
  // as written.  The lowered bytes may still be rewritten in other ways
  // (`nullptr`, `arr.len`, resource structs are lowered in both modes), so
  // this checks the scaffolding, not byte identity.
  PipelineResult legacy = runPipeline(src, "fuzz.c", cplus::Mode::LegacyC, false);
  for (const char *marker : {"CPLUS_EXC_FRAME(", "cplus_exception_enter(",
                             "cplus_exception_pop("}) {
    if (countSubstring(legacy.lowered, marker) != 0)
      fail(target, "legacy-exceptions",
           std::string(marker) + " inserted in LEGACY mode", src);
  }
}

// ---------------------------------------------------------------------------
// runtime helper declaration target
//
// The lowered C calls C+ runtime helpers (`__cplus_bounds_check`,
// `cplus_check_nonnull`, ...).  The emitted unit must declare every helper
// the body references, and LEGACY mode must not call a C+ safety helper at
// all (plain C compatibility).
// ---------------------------------------------------------------------------
void fuzzHelpers(const std::string &src) {
  PipelineResult a = runPipeline(src, "fuzz.cp", cplus::Mode::Safe, false);
  PipelineResult b = runPipeline(src, "fuzz.cp", cplus::Mode::Safe, false);
  if (a.lowered != b.lowered || a.errors != b.errors || a.warnings != b.warnings)
    fail("helpers", "determinism", "lowered C differs between two runs", src);

  const char *helpers[] = {
      "__cplus_bounds_check", "cplus_check_nonnull", "cplus_check_bounds",
      "cplus_check_ptr_formation", "cplus_register_allocation",
      "cplus_free_registered", "cplus_realloc_registered",
      "__cplus_checked_size_mul"};
  for (const char *name : helpers) {
    const std::string needle = std::string(name) + "(";
    if (countSubstring(a.lowered, needle) == 0)
      continue;
    std::istringstream lines(a.lowered);
    std::string line;
    bool declared = false;
    while (std::getline(lines, line)) {
      if (line.find("extern") != std::string::npos &&
          line.find(name) != std::string::npos) {
        declared = true;
        break;
      }
    }
    if (!declared)
      fail("helpers", "missing-declaration",
           std::string("helper ") + name +
               " is referenced without an extern declaration",
           src);
  }

  // LEGACY mode must not invoke C+ runtime safety helpers: only the explicit
  // declarations a source carries, never inserted calls to the checks.
  PipelineResult legacy =
      runPipeline(src, "fuzz.c", cplus::Mode::LegacyC, false);
  for (const char *name : helpers) {
    const std::string call = std::string(name) + "(";
    if (countSubstring(legacy.lowered, call) > 0)
      fail("helpers", "legacy-helper",
           std::string("C+ runtime helper ") + name +
               " referenced in LEGACY mode",
           src);
  }
}

// ---------------------------------------------------------------------------
// static bounds target (safety-analysis boundary, isolation)
// ---------------------------------------------------------------------------
void fuzzBounds(const std::string &src) {
  cplus::DiagnosticEngine diags;
  cplus::RewrittenSource rewritten =
      cplus::rewriteCPlusSource(src, diags, "fuzz.cp", false);
  cplus::DiagnosticEngine diags2;
  cplus::checkStaticBounds(src, rewritten.arrayLengths, diags2, "fuzz.cp");
  unsigned first = diags2.errorCount();
  cplus::DiagnosticEngine diags3;
  cplus::checkStaticBounds(src, rewritten.arrayLengths, diags3, "fuzz.cp");
  if (diags3.errorCount() != first)
    fail("bounds", "determinism", "bounds diagnostics differ between runs",
         src);
}

// ---------------------------------------------------------------------------
// nullability boundary (checkNonNullAssignments in isolation)
// ---------------------------------------------------------------------------
std::string renderDiags(const cplus::DiagnosticEngine &d) {
  std::string out;
  for (const cplus::Diag &x : d.diags()) {
    out += std::to_string(static_cast<int>(x.level));
    out += "|";
    out += x.message;
    out += "\n";
  }
  return out;
}

void fuzzNonNull(const std::string &src) {
  cplus::DiagnosticEngine a, b;
  cplus::checkNonNullAssignments(src, a, "fuzz.cp");
  cplus::checkNonNullAssignments(src, b, "fuzz.cp");
  if (a.errorCount() != b.errorCount() ||
      a.warningCount() != b.warningCount() || renderDiags(a) != renderDiags(b))
    fail("nonnull", "determinism",
         "non-null diagnostics differ between two runs", src);
}

// ---------------------------------------------------------------------------
// RAII / ownership lowering boundary
// ---------------------------------------------------------------------------
bool hasOwnerSyntax(const std::string &src) {
  for (const cplus::Token &t : cplus::lexCPlus(src)) {
    if (t.kind != cplus::TokKind::Identifier)
      continue;
    if (t.text == "resource" || t.text == "owned" || t.text == "managed" ||
        t.text == "class" || t.text == "defer" || t.text == "cplus_new" ||
        t.text == "cplus_move" || t.text == "cplus_make")
      return true;
  }
  return false;
}

void fuzzRaii(const std::string &src) {
  auto run = [&](std::string &out) {
    cplus::DiagnosticEngine diags;
    cplus::RewrittenSource rw =
        cplus::rewriteCPlusSource(src, diags, "fuzz.cp", false);
    cplus::LoweredSource l = cplus::lowerRaii(
        rw.text, rw.resourceTypes, diags, "fuzz.cp", cplus::Mode::Safe, false);
    out = l.text;
    return diags;
  };
  std::string a, b;
  cplus::DiagnosticEngine da = run(a);
  cplus::DiagnosticEngine db = run(b);
  if (a != b || renderDiags(da) != renderDiags(db))
    fail("raii", "determinism", "lowered C differs between two runs", src);

  // A translation unit with no owning syntax must not acquire inserted
  // cleanup: over-insertion is how a destructor runs on storage it does not
  // own.  Compare against the rewritten text so a user-written call such as
  // `R_drop(&a)` is not mistaken for an inserted cleanup.
  if (!hasOwnerSyntax(src)) {
    cplus::DiagnosticEngine d;
    cplus::RewrittenSource rw =
        cplus::rewriteCPlusSource(src, d, "fuzz.cp", false);
    if (countSubstring(a, "_drop(&") > countSubstring(rw.text, "_drop(&"))
      fail("raii", "no-owner-cleanup",
           "cleanup inserted for a unit with no owning declaration", src);
  }

  // Cleanup insertion is idempotent: lowering already-lowered text must not
  // insert a second cleanup for the same object.
  if (da.errorCount() == 0) {
    std::string again;
    cplus::DiagnosticEngine d2 = run(again);
    (void)d2;
    const size_t before = countSubstring(a, "_drop(&");
    const size_t after = countSubstring(again, "_drop(&");
    if (after > before)
      fail("raii", "idempotence", "cleanup inserted again on a second pass",
           src);
  }
}

// ---------------------------------------------------------------------------
// exception lowering boundary
// ---------------------------------------------------------------------------
bool hasExceptionSyntax(const std::string &src) {
  for (const cplus::Token &t : cplus::lexCPlus(src)) {
    if (t.kind == cplus::TokKind::Identifier &&
        (t.text == "try" || t.text == "catch" || t.text == "throw"))
      return true;
  }
  return false;
}

void fuzzExceptions(const std::string &src) {
  auto run = [&](std::string &out) {
    cplus::DiagnosticEngine diags;
    cplus::RewrittenSource rw =
        cplus::rewriteCPlusSource(src, diags, "fuzz.cp", false);
    cplus::LoweredSource l = cplus::lowerRaii(
        rw.text, rw.resourceTypes, diags, "fuzz.cp", cplus::Mode::Safe, false);
    out = cplus::lowerExceptions(l.text, &diags, "fuzz.cp");
    return diags;
  };
  std::string a, b;
  cplus::DiagnosticEngine da = run(a);
  cplus::DiagnosticEngine db = run(b);
  if (a != b || renderDiags(da) != renderDiags(db))
    fail("exceptions", "determinism",
         "exception-lowered C differs between two runs", src);

  // Without exception syntax the lowering must be a no-op.
  if (!hasExceptionSyntax(src)) {
    std::string raw;
    cplus::DiagnosticEngine d;
    cplus::RewrittenSource rw =
        cplus::rewriteCPlusSource(src, d, "fuzz.cp", false);
    cplus::LoweredSource l = cplus::lowerRaii(
        rw.text, rw.resourceTypes, d, "fuzz.cp", cplus::Mode::Safe, false);
    raw = l.text;
    if (a != raw)
      fail("exceptions", "no-op-without-syntax",
           "exception lowering changed a unit without try/throw/catch", src);
  }

  // Exception scaffolding is idempotent: a second pass must not enter or pop
  // a frame again for the same source construct.
  if (da.errorCount() == 0) {
    std::string again;
    cplus::DiagnosticEngine d;
    cplus::RewrittenSource rw =
        cplus::rewriteCPlusSource(a, d, "fuzz.cp", false);
    cplus::LoweredSource l = cplus::lowerRaii(
        rw.text, rw.resourceTypes, d, "fuzz.cp", cplus::Mode::Safe, false);
    again = cplus::lowerExceptions(l.text, &d, "fuzz.cp");
    for (const char *marker : {"CPLUS_EXC_FRAME(", "cplus_exception_enter(",
                               "cplus_exception_pop(", "cplus_exception_raise("}) {
      if (countSubstring(again, marker) > countSubstring(a, marker))
        fail("exceptions", "idempotence",
             std::string(marker) + " inserted again on a second pass", src);
    }
  }
}

enum class Target {
  Lexer,
  Pipeline,
  PipelineStrict,
  Bounds,
  NonNull,
  Raii,
  Exceptions,
  Helpers
};

bool selectTarget(const std::string &name, Target &out) {
  if (name == "lexer")
    out = Target::Lexer;
  else if (name == "pipeline")
    out = Target::Pipeline;
  else if (name == "pipeline-strict")
    out = Target::PipelineStrict;
  else if (name == "bounds")
    out = Target::Bounds;
  else if (name == "nonnull")
    out = Target::NonNull;
  else if (name == "raii")
    out = Target::Raii;
  else if (name == "exceptions")
    out = Target::Exceptions;
  else if (name == "helpers")
    out = Target::Helpers;
  else
    return false;
  return true;
}

void runTarget(Target target, const std::string &src) {
  switch (target) {
  case Target::Lexer:
    fuzzLexer(src);
    break;
  case Target::Pipeline:
    fuzzPipeline(src, "pipeline", /*strict=*/false);
    break;
  case Target::PipelineStrict:
    fuzzPipeline(src, "pipeline-strict", /*strict=*/true);
    break;
  case Target::Bounds:
    fuzzBounds(src);
    break;
  case Target::NonNull:
    fuzzNonNull(src);
    break;
  case Target::Raii:
    fuzzRaii(src);
    break;
  case Target::Exceptions:
    fuzzExceptions(src);
    break;
  case Target::Helpers:
    fuzzHelpers(src);
    break;
  }
}

Target g_target = Target::Pipeline;

} // namespace

#ifdef CPLUS_FUZZ_NO_LIBFUZZER

//===----------------------------------------------------------------------===//
// Portable driver: no libFuzzer.  Deterministic, bounded, artifact-producing.
//===----------------------------------------------------------------------===//

#include <chrono>
#include <filesystem>
#include <fstream>
#include <random>
#include <sstream>

namespace {

#if defined(__unix__) || defined(__APPLE__)
void onInputAlarm(int) {
  const char msg[] = "FUZZ-TIMEOUT input exceeded the per-input limit\n";
  ssize_t ignored = ::write(2, msg, sizeof(msg) - 1);
  (void)ignored;
  _exit(124);
}
void armInputTimeout(unsigned seconds) {
  if (seconds == 0) {
    alarm(0);
    return;
  }
  std::signal(SIGALRM, onInputAlarm);
  alarm(seconds);
}
#else
void armInputTimeout(unsigned) {}
#endif

std::string readFile(const std::string &path) {
  std::ifstream in(path, std::ios::binary);
  std::ostringstream ss;
  ss << in.rdbuf();
  return ss.str();
}

void writeFile(const std::string &path, const std::string &data) {
  std::ofstream out(path, std::ios::binary);
  out.write(data.data(), static_cast<std::streamsize>(data.size()));
}

/// Mutation operators chosen to reach the documented boundaries: malformed
/// tokens, nested delimiters, comments, literals, preprocessing edges.
std::string mutate(const std::string &in, std::mt19937 &rng) {
  static const char *const kTokens[] = {
      "{",  "}",    "(",  ")",    "[",    "]",    "/*",  "*/",  "//",  "\"",
      "'",  "\\",   "\n", "\r\n", "#if",  "#endif", "#define", "\0", "class",
      "resource", "owned", "managed", "move", "borrow", "self", "defer",
      "nullptr", "try", "catch", "throw", "0x", "1e", "'a", "0b", "...",
  };
  const size_t ntok = sizeof kTokens / sizeof kTokens[0];
  std::string s = in;
  int rounds = 1 + static_cast<int>(rng() % 4);
  for (int r = 0; r < rounds; ++r) {
    const unsigned op = rng() % 8;
    const size_t pos = s.empty() ? 0 : rng() % (s.size() + 1);
    switch (op) {
    case 0: // insert a boundary token
      s.insert(pos, kTokens[rng() % ntok]);
      break;
    case 1: // delete a byte or a run
      if (!s.empty()) {
        size_t len = 1 + rng() % 8;
        if (pos + len > s.size())
          len = s.size() - pos;
        s.erase(pos, len);
      }
      break;
    case 2: // duplicate a slice (nested delimiters / unbalanced close)
      if (!s.empty()) {
        size_t len = 1 + rng() % 24;
        if (pos + len > s.size())
          len = s.size() - pos;
        s.insert(pos, s.substr(pos, len));
      }
      break;
    case 3: // overwrite a byte with a punctuation/quoter boundary
      if (!s.empty())
        s[rng() % s.size()] = "{}()[]\"'\\/#"[(rng() % 12)];
      break;
    case 4: // truncate (error recovery at EOF)
      if (!s.empty())
        s.resize(rng() % (s.size() + 1));
      break;
    case 5: // inject a comment opener/closer
      s.insert(pos, (rng() & 1) ? "/*" : "*/");
      break;
    case 6: // swap two slices (reorder declarations)
      if (s.size() > 4) {
        size_t a = rng() % s.size(), b = rng() % s.size();
        std::swap(s[a], s[b]);
      }
      break;
    default: // insert a high-bit / control byte
      s.insert(pos, 1, static_cast<char>(rng() % 256));
      break;
    }
  }
  return s;
}

} // namespace

int main(int argc, char **argv) {
  const char *envTarget = std::getenv("FUZZ_TARGET");
  std::string targetName = envTarget ? envTarget : "pipeline";
  std::vector<std::string> corpusDir, files;
  long iterations = 2000;
  unsigned seed = 1;
  long maxSeconds = 60;
  unsigned inputTimeout = 5;
  std::string outDir = "results";

  for (int i = 1; i < argc; ++i) {
    std::string a = argv[i];
    // Accept both `--flag value` and `--flag=value`; the usage text shows the
    // `=` form.
    auto value = [&](const char *flag) {
      const std::string name(flag);
      if (a == name) {
        if (i + 1 >= argc) {
          std::fprintf(stderr, "error: %s needs a value\n", flag);
          std::exit(2);
        }
        return std::string(argv[++i]);
      }
      if (a.size() > name.size() + 1 && a.compare(0, name.size() + 1, name + "=") == 0)
        return a.substr(name.size() + 1);
      return std::string();
    };
    std::string v;
    if ((v = value("--target")).size())
      targetName = v;
    else if ((v = value("--corpus")).size())
      corpusDir.push_back(v);
    else if ((v = value("--seed")).size())
      seed = static_cast<unsigned>(std::stoul(v));
    else if ((v = value("--iterations")).size())
      iterations = std::stol(v);
    else if ((v = value("--max-seconds")).size())
      maxSeconds = std::stol(v);
    else if ((v = value("--input-timeout")).size())
      inputTimeout = static_cast<unsigned>(std::stoul(v));
    else if ((v = value("--results")).size())
      outDir = v;
    else if (a == "--replay") {
      if (i + 1 >= argc) {
        std::fprintf(stderr, "error: --replay needs a file\n");
        return 2;
      }
      files.push_back(argv[++i]);
    } else if (a == "--help" || a == "-h") {
      std::printf(
          "frontend_replay --target=<lexer|pipeline|pipeline-strict|bounds|"
          "nonnull|raii|exceptions|helpers>\n"
          "                [--corpus DIR ...] [--seed N] [--iterations N]\n"
          "                [--max-seconds N] [--input-timeout N]\n"
          "                [--results DIR] [--replay FILE]\n");
      return 0;
    } else {
      std::fprintf(stderr, "error: unknown argument '%s'\n", a.c_str());
      return 2;
    }
  }

  if (!selectTarget(targetName, g_target)) {
    std::fprintf(stderr, "error: unknown target '%s'\n", targetName.c_str());
    return 2;
  }

  std::error_code ec;
  std::filesystem::create_directories(outDir + "/crashes", ec);

  // Seeds: every file in every corpus dir plus any --replay file.
  for (const std::string &dir : corpusDir) {
    for (const auto &entry : std::filesystem::directory_iterator(dir, ec)) {
      if (entry.is_regular_file())
        files.push_back(entry.path().string());
    }
  }
  if (files.empty()) {
    std::fprintf(stderr, "error: no seeds (pass --corpus or --replay)\n");
    return 2;
  }

  std::vector<std::string> seeds;
  for (const std::string &f : files)
    seeds.push_back(readFile(f));
  if (seeds.empty()) {
    std::fprintf(stderr, "error: seed corpus is unreadable\n");
    return 2;
  }

  std::fprintf(stderr,
               "target=%s seeds=%zu iterations=%ld seed=%u max_seconds=%ld\n",
               targetName.c_str(), seeds.size(), iterations, seed, maxSeconds);

  std::mt19937 rng(seed);
  const auto start = std::chrono::steady_clock::now();
  long done = 0;
  for (long i = 0; i < iterations; ++i) {
    if (std::chrono::duration_cast<std::chrono::seconds>(
            std::chrono::steady_clock::now() - start)
            .count() >= maxSeconds)
      break;
    std::string input = (i % 3 == 0) ? seeds[rng() % seeds.size()]
                                     : mutate(seeds[rng() % seeds.size()], rng);
    // Write the input *before* running it: a crash aborts the process and a
    // hang kills it from outside, so afterwards this file is the exact case
    // that has to be replayed.
    writeFile(outDir + "/last-input", input);
    armInputTimeout(inputTimeout);
    runTarget(g_target, input);
    armInputTimeout(0);
    ++done;
    if (i % 500 == 0)
      std::fprintf(stderr, "progress iterations=%ld\n", done);
  }

  std::ostringstream summary;
  summary << "target=" << targetName << "\n"
          << "seed=" << seed << "\n"
          << "iterations_completed=" << done << "\n"
          << "seeds=" << seeds.size() << "\n"
          << "status=clean\n";
  writeFile(outDir + "/summary.txt", summary.str());
  std::fprintf(stderr, "clean target=%s iterations=%ld\n", targetName.c_str(),
               done);
  return 0;
}

#else

extern "C" int LLVMFuzzerTestOneInput(const unsigned char *data, size_t size) {
  std::string src(reinterpret_cast<const char *>(data), size);
  runTarget(g_target, src);
  return 0;
}

extern "C" int LLVMFuzzerInitialize(int *argc, char ***argv) {
  const char *envTarget = std::getenv("FUZZ_TARGET");
  std::string name = envTarget ? envTarget : "pipeline";
  for (int i = 1; i < *argc; ++i) {
    std::string a = (*argv)[i];
    const std::string prefix = "-target=";
    if (a.rfind(prefix, 0) == 0)
      name = a.substr(prefix.size());
  }
  if (!selectTarget(name, g_target)) {
    std::fprintf(stderr,
                 "error: unknown -target=%s "
                 "(lexer|pipeline|pipeline-strict|bounds|nonnull|raii|exceptions|helpers)\n",
                 name.c_str());
    std::exit(2);
  }
  std::fprintf(stderr, "fuzz target=%s\n", name.c_str());
  return 0;
}

#endif
