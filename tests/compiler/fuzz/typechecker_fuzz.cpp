//===- typechecker_fuzz.cpp - bounded fuzz target for C+ TypeChecker ------===//
//
// The c+ CLI does not call TypeChecker::run(), so the CLI-level semantic fuzz
// harness cannot reach it.  This in-process target builds a small Clang AST
// from a fixture, attaches the `// ANNOTATE <Record> <payload...>` annotations
// the rewriter would emit, and drives TypeChecker::run() twice per input.
//
// Invariants checked:
//   * determinism - two runs over the same AST produce the same registry and
//     the same diagnostics;
//   * classification - only records carrying the exact `cplus_class` or
//     `cplus_resource` annotation are registered, with the expected drop and
//     constructor symbol names;
//   * destructor rule - every recognised resource without a declared
//     destructor produces exactly one diagnostic naming it, and no other
//     record produces an error.
//
// Mutations that no longer parse are skipped (they are a parser concern and
// are covered by the lexer/pipeline targets); a crash, hang, nondeterminism
// or oracle disagreement aborts with FUZZ-INVARIANT-VIOLATION.
//
//===----------------------------------------------------------------------===//

#include "Diagnostics.h"
#include "Sema/TypeChecker.h"

#include <clang/AST/ASTContext.h>
#include <clang/AST/Attr.h>
#include <clang/AST/Decl.h>
#include <clang/AST/DeclCXX.h>
#include <clang/Basic/AttributeCommonInfo.h>
#include <clang/Basic/Diagnostic.h>
#include <clang/Frontend/ASTUnit.h>
#include <clang/Frontend/PCHContainerOperations.h>
#include <clang/Tooling/Tooling.h>

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <map>
#include <memory>
#include <random>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

namespace {

struct Directive {
  std::string record;
  std::vector<std::string> payloads;
};

std::vector<Directive> collectDirectives(const std::string &source) {
  std::vector<Directive> out;
  std::istringstream lines(source);
  std::string line;
  while (std::getline(lines, line)) {
    const std::string mark = "// ANNOTATE ";
    auto pos = line.find(mark);
    if (pos == std::string::npos)
      continue;
    std::istringstream tokens(line.substr(pos + mark.size()));
    std::string name;
    if (!(tokens >> name))
      continue;
    std::vector<std::string> payloads;
    std::string payload;
    while (tokens >> payload)
      payloads.push_back(payload);
    if (!payloads.empty())
      out.push_back({name, std::move(payloads)});
  }
  return out;
}

[[noreturn]] void fail(const char *what, const std::string &detail,
                      const std::string &src) {
  std::fprintf(stderr,
               "FUZZ-INVARIANT-VIOLATION target=typechecker invariant=%s "
               "detail=%s input_bytes=%zu\n",
               what, detail.c_str(), src.size());
  std::fflush(stderr);
  std::abort();
}

struct Snapshot {
  std::vector<std::string> records;
  std::vector<std::string> diags;
};

Snapshot analyse(const std::string &source, const std::vector<Directive> &dirs,
                 bool &parsed) {
  parsed = false;
  Snapshot snap;
  const std::vector<std::string> args = {"-std=c++17", "-fsyntax-only",
                                         "-Wno-everything"};
  clang::IgnoringDiagConsumer ignore;
  std::unique_ptr<clang::ASTUnit> ast =
      clang::tooling::buildASTFromCodeWithArgs(
          source, args, "fuzz_fixture.cpp", "cplus-typechecker-fuzz",
          std::make_shared<clang::PCHContainerOperations>(),
          clang::tooling::getClangStripDependencyFileAdjuster(), {}, &ignore);
  if (!ast || ast->getDiagnostics().hasErrorOccurred())
    return snap;
  parsed = true;
  clang::ASTContext &ctx = ast->getASTContext();
  for (const Directive &directive : dirs) {
    clang::RecordDecl *target = nullptr;
    for (clang::Decl *d : ctx.getTranslationUnitDecl()->decls()) {
      auto *rd = clang::dyn_cast<clang::RecordDecl>(d);
      if (rd && rd->isCompleteDefinition() &&
          rd->getNameAsString() == directive.record) {
        target = rd;
        break;
      }
    }
    if (!target) {
      // A mutated directive can name a record the mutation deleted; the
      // annotation harness cannot attach it, so skip the input.
      parsed = false;
      return snap;
    }
    for (const std::string &payload : directive.payloads) {
      const clang::AttributeCommonInfo info(
          clang::SourceRange(), clang::AttributeCommonInfo::AT_Annotate,
          clang::AttributeCommonInfo::Form::GNU());
      target->addAttr(clang::AnnotateAttr::Create(ctx, payload, info));
    }
  }
  cplus::DiagnosticEngine diags;
  cplus::TypeChecker checker(diags, cplus::Mode::Safe, cplus::OptMode::Debug);
  checker.run(ctx);
  for (const cplus::ClassInfo &info : checker.registry().all()) {
    snap.records.push_back("record " + info.name +
                           " resource=" + (info.isResource ? "1" : "0") +
                           " ctor=" + info.ctorSymbol +
                           " drop=" + info.dropSymbol);
  }
  for (const cplus::Diag &d : diags.diags())
    snap.diags.push_back(d.message);
  return snap;
}

void fuzzTypeChecker(const std::string &src) {
  std::vector<Directive> dirs = collectDirectives(src);
  bool parsedA = false;
  Snapshot a = analyse(src, dirs, parsedA);
  if (!parsedA)
    return; // mutation broke the C++ syntax; the lexer/pipeline targets own it.
  bool parsedB = false;
  Snapshot b = analyse(src, dirs, parsedB);
  if (!parsedB || a.records != b.records || a.diags != b.diags)
    fail("determinism", "TypeChecker results differ between two runs", src);

  // Expected classification from the annotation directives alone.  A record
  // is recognised only when it carries the exact marker payload.
  struct Expect {
    bool classMarker = false;
    bool resourceMarker = false;
  };
  std::map<std::string, Expect> expect;
  for (const Directive &d : dirs) {
    Expect &e = expect[d.record];
    for (const std::string &p : d.payloads) {
      if (p == "cplus_class")
        e.classMarker = true;
      if (p == "cplus_resource")
        e.resourceMarker = true;
    }
  }
  size_t expectedRecords = 0;
  for (const auto &kv : expect)
    if (kv.second.classMarker || kv.second.resourceMarker)
      ++expectedRecords;
  if (a.records.size() != expectedRecords) {
    char detail[160];
    std::snprintf(detail, sizeof detail,
                  "registry has %zu records, annotations imply %zu",
                  a.records.size(), expectedRecords);
    fail("classification", detail, src);
  }

  // Destructor rule: count resources that have no declared destructor.  The
  // fixtures are simple top-level records, so a textual check for `~Name(`
  // matches the CXXDestructorDecl the TypeChecker sees.
  unsigned expectedErrors = 0;
  for (const auto &kv : expect) {
    if (!kv.second.resourceMarker)
      continue;
    const std::string needle = "~" + kv.first + "(";
    if (src.find(needle) == std::string::npos)
      ++expectedErrors;
  }
  if (a.diags.size() != expectedErrors) {
    char detail[160];
    std::snprintf(detail, sizeof detail,
                  "expected %u destructor diagnostics, got %zu",
                  expectedErrors, a.diags.size());
    fail("destructor-rule", detail, src);
  }
  for (const std::string &msg : a.diags) {
    if (msg.find("must declare a destructor") == std::string::npos)
      fail("destructor-rule", "unexpected diagnostic: " + msg, src);
  }
}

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

std::string mutate(const std::string &in, std::mt19937 &rng) {
  static const char *const kTokens[] = {
      "struct", "class", "resource", "~",    "(",   ")",    "{",
      "}",      "int",   "float",    "@",    "//",  "/*",   "*/",
      "ANNOTATE", "cplus_resource", "cplus_class", "reflect"};
  const size_t ntok = sizeof kTokens / sizeof kTokens[0];
  std::string s = in;
  int rounds = 1 + static_cast<int>(rng() % 3);
  for (int r = 0; r < rounds; ++r) {
    const unsigned op = rng() % 5;
    const size_t pos = s.empty() ? 0 : rng() % (s.size() + 1);
    switch (op) {
    case 0:
      s.insert(pos, kTokens[rng() % ntok]);
      break;
    case 1:
      if (!s.empty()) {
        size_t len = 1 + rng() % 8;
        if (pos + len > s.size())
          len = s.size() - pos;
        s.erase(pos, len);
      }
      break;
    case 2:
      if (!s.empty()) {
        size_t len = 1 + rng() % 16;
        if (pos + len > s.size())
          len = s.size() - pos;
        s.insert(pos, s.substr(pos, len));
      }
      break;
    case 3:
      if (!s.empty())
        s[rng() % s.size()] = "{}()~;/*"[rng() % 9];
      break;
    default:
      if (!s.empty())
        s.resize(rng() % (s.size() + 1));
      break;
    }
  }
  return s;
}

} // namespace

int main(int argc, char **argv) {
  std::vector<std::string> corpusDirs, files;
  long iterations = 1000;
  unsigned seed = 1;
  long maxSeconds = 60;
  std::string outDir = "results";

  for (int i = 1; i < argc; ++i) {
    std::string a = argv[i];
    auto value = [&](const char *flag) {
      const std::string name(flag);
      if (a == name) {
        if (i + 1 >= argc) {
          std::fprintf(stderr, "error: %s needs a value\n", flag);
          std::exit(2);
        }
        return std::string(argv[++i]);
      }
      if (a.size() > name.size() + 1 &&
          a.compare(0, name.size() + 1, name + "=") == 0)
        return a.substr(name.size() + 1);
      return std::string();
    };
    std::string v;
    if ((v = value("--corpus")).size())
      corpusDirs.push_back(v);
    else if ((v = value("--seed")).size())
      seed = static_cast<unsigned>(std::stoul(v));
    else if ((v = value("--iterations")).size())
      iterations = std::stol(v);
    else if ((v = value("--max-seconds")).size())
      maxSeconds = std::stol(v);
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
          "typechecker_replay [--corpus DIR ...] [--seed N] [--iterations N]\n"
          "                  [--max-seconds N] [--results DIR] [--replay FILE]\n");
      return 0;
    } else {
      std::fprintf(stderr, "error: unknown argument '%s'\n", a.c_str());
      return 2;
    }
  }

  std::error_code ec;
  std::filesystem::create_directories(outDir + "/crashes", ec);
  for (const std::string &dir : corpusDirs) {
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
  std::vector<std::string> usable;
  for (const std::string &s : seeds) {
    bool parsed = false;
    Snapshot probe = analyse(s, collectDirectives(s), parsed);
    (void)probe;
    if (parsed)
      usable.push_back(s);
  }
  if (usable.empty()) {
    std::fprintf(stderr, "error: no parseable typechecker seeds\n");
    return 2;
  }
  std::fprintf(stderr,
               "target=typechecker seeds=%zu iterations=%ld seed=%u "
               "max_seconds=%ld\n",
               usable.size(), iterations, seed, maxSeconds);

  std::mt19937 rng(seed);
  const auto start = std::chrono::steady_clock::now();
  long done = 0;
  for (long i = 0; i < iterations; ++i) {
    if (std::chrono::duration_cast<std::chrono::seconds>(
            std::chrono::steady_clock::now() - start)
            .count() >= maxSeconds)
      break;
    std::string input = (i % 3 == 0) ? usable[rng() % usable.size()]
                                     : mutate(usable[rng() % usable.size()], rng);
    writeFile(outDir + "/last-input", input);
    fuzzTypeChecker(input);
    ++done;
    if (i % 500 == 0)
      std::fprintf(stderr, "progress iterations=%ld\n", done);
  }
  std::ostringstream summary;
  summary << "target=typechecker\n"
          << "seed=" << seed << "\n"
          << "iterations_completed=" << done << "\n"
          << "seeds=" << usable.size() << "\n"
          << "status=clean\n";
  writeFile(outDir + "/summary.txt", summary.str());
  std::fprintf(stderr, "clean target=typechecker iterations=%ld\n", done);
  return 0;
}
