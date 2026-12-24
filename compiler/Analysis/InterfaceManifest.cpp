//===- InterfaceManifest.cpp - cross-TU interface manifests (#385) --------===//
//
// Emits a stable, line-oriented manifest of externally visible declarations
// beside each object produced by `c+ build -c`, and compares manifests during
// builds that link multiple source/object TUs. No ABI or runtime change.
//
//===----------------------------------------------------------------------===//

#include "Analysis/InterfaceManifest.h"

#include <clang/AST/ASTContext.h>
#include <clang/AST/Decl.h>
#include <clang/AST/RecordLayout.h>
#include <clang/AST/RecursiveASTVisitor.h>
#include <clang/Basic/SourceManager.h>
#include <clang/Basic/TargetInfo.h>
#include <clang/Frontend/ASTUnit.h>
#include <clang/Frontend/PCHContainerOperations.h>
#include <clang/Tooling/Tooling.h>

#include <fstream>
#include <sstream>

using namespace clang;

namespace cplus {
namespace {

const char *kHeader = "cplus-interface 1";

std::string dataModelOf(ASTContext &ctx) {
  const TargetInfo &ti = ctx.getTargetInfo();
  std::ostringstream os;
  os << ti.getTriple().str() << " ptr=" << ti.getPointerWidth(LangAS::Default)
     << " char=" << ti.getCharWidth() << " int=" << ti.getIntWidth()
     << " long=" << ti.getLongWidth()
     << " longlong=" << ti.getLongLongWidth();
  return os.str();
}

std::string describeType(QualType t, ASTContext &ctx, bool layout);

std::string describeFunctionType(const FunctionProtoType *fpt,
                                 ASTContext &ctx) {
  std::string s = describeType(fpt->getReturnType(), ctx, true) + "(";
  for (unsigned i = 0; i < fpt->getNumParams(); ++i) {
    if (i)
      s += ",";
    s += describeType(fpt->getParamType(i), ctx, true);
  }
  if (fpt->isVariadic()) {
    if (fpt->getNumParams())
      s += ",";
    s += "...";
  }
  s += ")";
  return s;
}

std::string describeType(QualType t, ASTContext &ctx, bool layout) {
  if (t.isNull())
    return "?";
  std::string q;
  if (t.isConstQualified())
    q += "const ";
  if (t.isVolatileQualified())
    q += "volatile ";
  QualType ct = t.getCanonicalType();
  if (ct->isPointerType()) {
    QualType p = ct->getPointeeType();
    std::string outer = p.isConstQualified() ? "const " : "";
    return q + outer + "*" + describeType(p.getUnqualifiedType(), ctx, false);
  }
  if (const auto *fpt = ct->getAs<FunctionProtoType>())
    return q + describeFunctionType(fpt, ctx);
  if (const auto *fnt = ct->getAs<FunctionNoProtoType>()) {
    (void)fnt;
    return "unprototyped";
  }
  if (const auto *rd = ct->getAsRecordDecl()) {
    std::string base = std::string(rd->isUnion() ? "union " : "struct ") +
                       (rd->getName().empty() ? "<anonymous>" : rd->getNameAsString());
    if (!layout)
      return q + base;
    const RecordDecl *def = rd->getDefinition();
    if (!def)
      return q + base;
    const ASTRecordLayout &rl = ctx.getASTRecordLayout(def);
    const TypeInfo ti = ctx.getTypeInfo(ct);
    std::string out = q + base + "{size=" + std::to_string(ti.Width) +
                      ",align=" + std::to_string(ti.Align) + ",fields=";
    for (const FieldDecl *f : def->fields()) {
      out += describeType(f->getType(), ctx, true) + "@" +
             std::to_string(rl.getFieldOffset(f->getFieldIndex())) + ";";
    }
    return out + "}";
  }
  if (const auto *ed = dyn_cast_or_null<EnumDecl>(ct->getAsTagDecl())) {
    std::string base = "enum " +
                       (ed->getName().empty() ? std::string("<anonymous>")
                                              : ed->getNameAsString());
    if (!layout)
      return q + base;
    const TypeInfo ti = ctx.getTypeInfo(ct);
    return q + base + "{size=" + std::to_string(ti.Width) + "}";
  }
  return q + ct.getAsString();
}

std::string signatureOf(const FunctionDecl *fd, ASTContext &ctx) {
  const QualType ft = fd->getType();
  if (const auto *fpt = ft->getAs<FunctionProtoType>()) {
    std::string s = describeFunctionType(fpt, ctx);
    if (const auto *cc = ft->getAs<FunctionProtoType>(); cc) {
      CallingConv conv = cc->getCallConv();
      if (conv != CC_C)
        s += " cc=" + std::to_string(static_cast<int>(conv));
    }
    return s;
  }
  return "unprototyped";
}

} // namespace

bool extractInterfaceManifest(const std::string &loweredC,
                              const std::vector<std::string> &args,
                              const std::string &fileName,
                              InterfaceManifest &out, std::string *err) {
  std::vector<std::string> parseArgs;
  for (const auto &a : args)
    if (a.rfind("-I", 0) == 0 || a.rfind("-D", 0) == 0 ||
        a.rfind("-std=", 0) == 0)
      parseArgs.push_back(a);
#ifdef CPLUS_CLANG_RESOURCE_DIR
  parseArgs.push_back(std::string("-resource-dir=") + CPLUS_CLANG_RESOURCE_DIR);
#endif
  parseArgs.push_back("-fsyntax-only");
  IgnoringDiagConsumer ignore;
  std::unique_ptr<ASTUnit> ast = tooling::buildASTFromCodeWithArgs(
      loweredC, parseArgs, fileName + ".iface.c", "cplus-interface",
      std::make_shared<PCHContainerOperations>(),
      tooling::getClangStripDependencyFileAdjuster(), {}, &ignore);
  if (!ast || ast->getDiagnostics().hasErrorOccurred()) {
    if (err)
      *err = "lowered source did not parse for interface extraction";
    return false;
  }
  ASTContext &ctx = ast->getASTContext();
  SourceManager &sm = ctx.getSourceManager();
  out = InterfaceManifest{};
  out.target = ctx.getTargetInfo().getTriple().str();
  out.dataModel = dataModelOf(ctx);
#ifdef CPLUS_VERSION_STRING
  out.compilerAbi = std::string("cplus-") + CPLUS_VERSION_STRING;
#else
  out.compilerAbi = "cplus-unknown";
#endif

  struct Collector : RecursiveASTVisitor<Collector> {
    ASTContext &ctx;
    SourceManager &sm;
    InterfaceManifest &m;
    Collector(ASTContext &c, SourceManager &s, InterfaceManifest &mm)
        : ctx(c), sm(s), m(mm) {}
    static bool generatedName(const std::string &n) {
      return n.rfind("__cplus", 0) == 0 || n.rfind("_cplus_", 0) == 0;
    }
    bool VisitFunctionDecl(FunctionDecl *fd) {
      if (fd->isImplicit() || fd->getStorageClass() == SC_Static)
        return true;
      SourceLocation loc = fd->getLocation();
      if (loc.isValid() && sm.isInSystemHeader(loc))
        return true;
      const std::string name = fd->getNameAsString();
      if (name.empty() || generatedName(name))
        return true;
      m.symbols[name] = signatureOf(fd, ctx);
      return true;
    }
    bool VisitVarDecl(VarDecl *vd) {
      if (vd->isImplicit() || vd->getStorageClass() == SC_Static ||
          !vd->isFileVarDecl())
        return true;
      SourceLocation loc = vd->getLocation();
      if (loc.isValid() && sm.isInSystemHeader(loc))
        return true;
      const std::string name = vd->getNameAsString();
      if (name.empty() || generatedName(name))
        return true;
      m.symbols[name] = describeType(vd->getType(), ctx, true);
      return true;
    }
  } collector(ctx, sm, out);
  collector.TraverseDecl(ctx.getTranslationUnitDecl());
  return true;
}

std::string interfaceManifestPathForObject(const std::string &objectPath) {
  return objectPath + ".cplus-interface";
}

bool writeInterfaceManifestFile(const std::string &path,
                                const InterfaceManifest &manifest,
                                std::string *err) {
  std::ofstream os(path, std::ios::binary | std::ios::trunc);
  if (!os) {
    if (err)
      *err = "cannot open '" + path + "' for writing";
    return false;
  }
  os << kHeader << "\n";
  os << "target " << manifest.target << "\n";
  os << "data-model " << manifest.dataModel << "\n";
  os << "compiler-abi " << manifest.compilerAbi << "\n";
  for (const auto &kv : manifest.symbols)
    os << "sym " << kv.first << " " << kv.second << "\n";
  if (!os.good()) {
    if (err)
      *err = "write failed for '" + path + "'";
    return false;
  }
  return true;
}

bool readInterfaceManifestFile(const std::string &path,
                               InterfaceManifest &out, std::string *err) {
  std::ifstream is(path);
  if (!is) {
    if (err)
      *err = "cannot open interface manifest '" + path + "'";
    return false;
  }
  std::string line;
  if (!std::getline(is, line) || line != kHeader) {
    if (err)
      *err = "unsupported or malformed interface manifest header in '" + path +
             "'";
    return false;
  }
  out = InterfaceManifest{};
  while (std::getline(is, line)) {
    if (line.empty())
      continue;
    std::istringstream ls(line);
    std::string tag;
    ls >> tag;
    if (tag == "target")
      ls >> out.target;
    else if (tag == "data-model") {
      std::string rest;
      std::getline(ls, rest);
      if (!rest.empty() && rest[0] == ' ')
        rest.erase(0, 1);
      out.dataModel = rest;
    } else if (tag == "compiler-abi")
      ls >> out.compilerAbi;
    else if (tag == "sym") {
      std::string name, rest;
      if (!(ls >> name) || !std::getline(ls, rest) || rest.size() < 2) {
        if (err)
          *err = "malformed symbol line in '" + path + "': " + line;
        return false;
      }
      out.symbols[name] = rest.substr(1);
    } else {
      if (err)
        *err = "unknown interface manifest field in '" + path + "': " + tag;
      return false;
    }
  }
  return true;
}

size_t compareInterfaceManifests(
    const std::vector<std::pair<std::string, InterfaceManifest>> &manifests,
    std::vector<std::string> &issues) {
  size_t before = issues.size();
  for (size_t i = 0; i < manifests.size(); ++i) {
    for (size_t j = i + 1; j < manifests.size(); ++j) {
      const auto &a = manifests[i];
      const auto &b = manifests[j];
      if (a.second.dataModel != b.second.dataModel &&
          !a.second.dataModel.empty() && !b.second.dataModel.empty()) {
        issues.push_back("target/data-model mismatch between '" + a.first +
                         "' (" + a.second.dataModel + ") and '" + b.first +
                         "' (" + b.second.dataModel + ")");
      } else if (!a.second.compilerAbi.empty() &&
                 !b.second.compilerAbi.empty() &&
                 a.second.compilerAbi != b.second.compilerAbi) {
        issues.push_back("compiler ABI mismatch between '" + a.first + "' (" +
                         a.second.compilerAbi + ") and '" + b.first + "' (" +
                         b.second.compilerAbi + ")");
      }
      for (const auto &kv : a.second.symbols) {
        auto bit = b.second.symbols.find(kv.first);
        if (bit == b.second.symbols.end())
          continue;
        if (kv.second == bit->second)
          continue;
        if (kv.second == "unprototyped" || bit->second == "unprototyped")
          continue; // C unprototyped declaration is compatible with any shape
        issues.push_back("declaration mismatch for symbol '" + kv.first +
                         "': '" + kv.second + "' in '" + a.first + "' vs '" +
                         bit->second + "' in '" + b.first + "'");
      }
    }
  }
  return issues.size() - before;
}

} // namespace cplus
