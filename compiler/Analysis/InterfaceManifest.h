#ifndef CPLUS_INTERFACE_MANIFEST_H
#define CPLUS_INTERFACE_MANIFEST_H

#include <map>
#include <string>
#include <utility>
#include <vector>

namespace cplus {

/// Machine-readable view of a translation unit's external interface (#385):
/// the target/data model/compiler ABI plus a canonical signature for every
/// externally visible function and file-scope variable declared or defined in
/// the TU. Emitted beside the object (`<object>.cplus-interface`) and compared
/// when multiple TUs or objects are linked together so incompatible
/// declarations are rejected even when the native linker accepts them.
struct InterfaceManifest {
  std::string target;
  std::string dataModel;
  std::string compilerAbi;
  std::map<std::string, std::string> symbols;
};

/// Build a manifest from lowered C that already parses. Returns false and
/// fills `err` when the source cannot be parsed (missing manifest is UNKNOWN,
/// never an implicit compatibility pass).
bool extractInterfaceManifest(const std::string &loweredC,
                              const std::vector<std::string> &args,
                              const std::string &fileName,
                              InterfaceManifest &out, std::string *err);

bool writeInterfaceManifestFile(const std::string &path,
                                const InterfaceManifest &manifest,
                                std::string *err);

bool readInterfaceManifestFile(const std::string &path,
                               InterfaceManifest &out, std::string *err);

std::string interfaceManifestPathForObject(const std::string &objectPath);

/// Compare manifests pairwise and append one human-readable description per
/// incompatible symbol (citing both declaring artifacts), plus target/ABI
/// mismatches. Returns the number of issues found.
size_t compareInterfaceManifests(
    const std::vector<std::pair<std::string, InterfaceManifest>> &manifests,
    std::vector<std::string> &issues);

} // namespace cplus

#endif
