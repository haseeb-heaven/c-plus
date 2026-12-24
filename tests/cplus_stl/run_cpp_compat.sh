#!/bin/sh
# C++ source-compatibility and system-header-neutrality gate for the C+ STL work.
#
# Unchanged C++ programs using std::vector<int>, std::string and std::map are
# compiled with the host C++ toolchain (no rewriting, no C+ flags).  The system
# C++ headers that each program actually includes are discovered with the
# compiler's own -M dependency output, hashed BEFORE the run and hashed again
# AFTER the whole run (which also compiles any new cplus/stl headers and
# examples/cplus_stl programs found in the tree).  Any byte-level difference in
# a system header fails the gate.  POSIX sh only; no Python.
#
# Prints: CPLUS_STL_CPP <checks> <pass> <fail>
# Full before/after hash manifests are kept in build/cplus_stl/.
set -u

SCRIPT_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
ROOT=$(CDPATH= cd -- "$SCRIPT_DIR/../.." && pwd)
SRC_ROOT=${CPLUS_STL_SOURCE_ROOT:-$ROOT}
OUT="$ROOT/build/cplus_stl"
. "$ROOT/scripts/portable_timeout.sh"
mkdir -p "$OUT" || exit 2

WORK=${TMPDIR:-/tmp}/cplus_stl_cpp_$$
mkdir -p "$WORK" || exit 2
trap 'rm -rf "$WORK"' EXIT HUP INT TERM

checks=0; pass=0; fail=0
note() { echo "CPLUS_STL_CPP note $*" >&2; }
ok() { checks=$((checks + 1)); pass=$((pass + 1)); echo "PASS $1"; }
bad() { checks=$((checks + 1)); fail=$((fail + 1)); echo "FAIL $1: $2" >&2; }

# --- toolchain -------------------------------------------------------------
if [ -n "${CXX:-}" ]; then
  CXX_BIN=$CXX
elif command -v clang++ >/dev/null 2>&1; then
  CXX_BIN=$(command -v clang++)
elif command -v c++ >/dev/null 2>&1; then
  CXX_BIN=$(command -v c++)
else
  CXX_BIN=
fi
if [ -z "$CXX_BIN" ] || ! "$CXX_BIN" --version >/dev/null 2>&1; then
  echo "CPLUS_STL_CPP FAIL no usable C++ compiler (set CXX)" >&2
  echo "CPLUS_STL_CPP 1 0 1"
  exit 1
fi
if command -v shasum >/dev/null 2>&1; then
  hash_one() { shasum -a 256 "$1" | awk '{print $1}'; }
elif command -v sha256sum >/dev/null 2>&1; then
  hash_one() { sha256sum "$1" | awk '{print $1}'; }
else
  echo "CPLUS_STL_CPP FAIL no SHA-256 tool" >&2
  echo "CPLUS_STL_CPP 1 0 1"
  exit 1
fi
ok "cxx_toolchain:$CXX_BIN"

# --- unchanged C++ sources, written verbatim into a scratch dir ------------
cat > "$WORK/vector_int.cpp" <<'EOF'
#include <vector>
#include <cstdio>
int main() {
    std::vector<int> v;
    v.push_back(3);
    v.push_back(1);
    v.push_back(4);
    v.push_back(1);
    int sum = 0;
    for (std::vector<int>::const_iterator it = v.begin(); it != v.end(); ++it)
        sum += *it;
    std::printf("CPP_VECTOR_INT count=%zu sum=%d\n", v.size(), sum);
    return (v.size() == 4 && sum == 9) ? 0 : 1;
}
EOF
cat > "$WORK/string.cpp" <<'EOF'
#include <string>
#include <cstdio>
int main() {
    std::string s("hello");
    s.append(" world");
    std::string tail = s.substr(6);
    std::printf("CPP_STRING size=%zu tail=%s\n", s.size(), tail.c_str());
    return (s.size() == 11 && tail == "world") ? 0 : 1;
}
EOF
cat > "$WORK/map.cpp" <<'EOF'
#include <map>
#include <string>
#include <cstdio>
int main() {
    std::map<std::string, int> m;
    m["alpha"] = 1;
    m["beta"] = 2;
    m["gamma"] = 3;
    int sum = 0;
    for (std::map<std::string, int>::const_iterator it = m.begin();
         it != m.end(); ++it)
        sum += it->second;
    std::printf("CPP_MAP entries=%zu sum=%d first=%s last=%s\n", m.size(), sum,
                m.begin()->first.c_str(), m.rbegin()->first.c_str());
    return (m.size() == 3 && sum == 6 && m.begin()->first == "alpha" &&
            m.rbegin()->first == "gamma") ? 0 : 1;
}
EOF

# --- discover the real system headers pulled in by those sources -----------
discover_headers() {
  for f in "$WORK/vector_int.cpp" "$WORK/string.cpp" "$WORK/map.cpp"; do
    "$CXX_BIN" -std=c++17 -M "$f" 2>/dev/null
  done | sed 's/\\/ /g' | awk -v work="$WORK" '{for (i = 1; i <= NF; i++)
      if (substr($i, 1, 1) == "/" && index($i, work "/") != 1) print $i}' \
    | sort -u
}
make_manifest() {
  while IFS= read -r h; do
    [ -f "$h" ] || continue
    printf '%s  %s\n' "$(hash_one "$h")" "$h"
  done
}
discover_headers > "$WORK/headers.txt"
if [ "$(wc -l < "$WORK/headers.txt" | tr -d ' ')" -lt 3 ]; then
  bad "header_discovery" "fewer than 3 system headers found"
else
  ok "header_discovery:$(wc -l < "$WORK/headers.txt" | tr -d ' ')_headers"
fi
for anchor in vector string map; do
  if grep -Eq "/$anchor$" "$WORK/headers.txt"; then
    ok "cpp_header_anchor:$anchor"
  else
    bad "cpp_header_anchor:$anchor" "system <$anchor> header not found by -M"
  fi
done
make_manifest < "$WORK/headers.txt" > "$WORK/before.sha"
cp "$WORK/before.sha" "$OUT/cpp_headers_before.txt"

# --- compile and RUN the unchanged C++ programs -----------------------------
for spec in vector_int:CPP_VECTOR_INT string:CPP_STRING map:CPP_MAP; do
  name=${spec%%:*}; tag=${spec#*:}
  if "$CXX_BIN" -std=c++17 -O2 -Wall -Wextra -pedantic \
       "$WORK/$name.cpp" -o "$WORK/$name.bin" >"$WORK/$name.build.log" 2>&1; then
    ok "cpp_compile:$name"
  else
    bad "cpp_compile:$name" "compiler rejected unchanged C++ source"
    tail -6 "$WORK/$name.build.log" >&2
    continue
  fi
  if timeout 30 "$WORK/$name.bin" >"$WORK/$name.out" 2>"$WORK/$name.err"; then
    ok "cpp_run:$name"
  else
    bad "cpp_run:$name" "program exited nonzero"
    cat "$WORK/$name.err" >&2
    continue
  fi
  if grep -Eq "^$tag " "$WORK/$name.out" && [ ! -s "$WORK/$name.err" ]; then
    ok "cpp_result:$name:$(cat "$WORK/$name.out")"
  else
    bad "cpp_result:$name" "unexpected stdout/stderr"
    cat "$WORK/$name.out" "$WORK/$name.err" >&2
  fi
done

# --- C+ compiler, if available: exercise every new header and example ------
CPLUS_BIN=${CPLUS_BIN:-}
if [ -z "$CPLUS_BIN" ] || [ ! -x "$CPLUS_BIN" ]; then
  for cand in "$ROOT/build/c+" "$ROOT/build-alpha/c+"; do
    if [ -x "$cand" ]; then CPLUS_BIN=$cand; break; fi
  done
fi
case "$CPLUS_BIN" in
  /*) ;;
  *) CPLUS_BIN=$(CDPATH= cd -- "$(dirname -- "$CPLUS_BIN")" 2>/dev/null && pwd)/$(basename -- "$CPLUS_BIN") ;;
esac

hdr_list="$WORK/cplus_headers.txt"
: > "$hdr_list"
for d in "$SRC_ROOT/cplus/stl" "$SRC_ROOT/stdlib/cplus/stl"; do
  find "$d" -type f -name '*.hp' 2>/dev/null >> "$hdr_list"
done
if [ -s "$hdr_list" ]; then
  if [ -z "$CPLUS_BIN" ] || [ ! -x "$CPLUS_BIN" ]; then
    bad "cplus_header_exercise" "headers present but no C+ compiler (set CPLUS_BIN)"
  else
    while IFS= read -r h; do
      printf '#include "%s"\nint main(void) { return 0; }\n' "$h" > "$WORK/hdr_probe.cp"
      if "$CPLUS_BIN" "$WORK/hdr_probe.cp" --default --no-werror --sanitize=none \
           -I"$SRC_ROOT" -I"$SRC_ROOT/third_party/ctl" \
           -c -o "$WORK/hdr_probe.o" >"$WORK/hdr_probe.log" 2>&1; then
        ok "cplus_header:$(basename -- "$h")"
      else
        bad "cplus_header:$(basename -- "$h")" "C+ compile failed"
        tail -6 "$WORK/hdr_probe.log" >&2
      fi
    done < "$hdr_list"
  fi
else
  note "no cplus/stl headers found yet; hash window covers C++ compilation only"
fi

ex_list="$WORK/cplus_examples.txt"
: > "$ex_list"
find "$SRC_ROOT/examples/cplus_stl" -type f -name '*.cp' 2>/dev/null \
  | grep -v 'shim'  >> "$ex_list"  # internal --legacy-C shims are not examples
if [ -s "$ex_list" ]; then
  if [ -z "$CPLUS_BIN" ] || [ ! -x "$CPLUS_BIN" ]; then
    bad "cplus_example_exercise" "examples present but no C+ compiler (set CPLUS_BIN)"
  else
    while IFS= read -r src; do
      rel=${src#"$SRC_ROOT"/}
      if (cd "$SRC_ROOT" && "$CPLUS_BIN" "$rel" --default --no-werror \
           --sanitize=none -I. -Ithird_party/ctl \
           -c -o "$WORK/ex.o") >"$WORK/ex.log" 2>&1; then
        ok "cplus_example:$(basename -- "$src")"
      else
        bad "cplus_example:$(basename -- "$src")" "C+ compile failed"
        tail -6 "$WORK/ex.log" >&2
      fi
    done < "$ex_list"
  fi
else
  note "no examples/cplus_stl programs found yet"
fi

# --- system headers must be byte-identical after the whole run -------------
make_manifest < "$WORK/headers.txt" > "$WORK/after.sha"
cp "$WORK/after.sha" "$OUT/cpp_headers_after.txt"
if diff -u "$WORK/before.sha" "$WORK/after.sha" > "$OUT/cpp_headers_diff.txt" 2>&1; then
  ok "system_headers_unchanged:$(wc -l < "$WORK/after.sha" | tr -d ' ')_files"
else
  bad "system_headers_unchanged" "system C++ header hashes changed"
  head -20 "$OUT/cpp_headers_diff.txt" >&2
fi
for anchor in vector string map; do
  line=$(grep -E "  .*/$anchor$" "$OUT/cpp_headers_before.txt" | head -1)
  [ -n "$line" ] && echo "CPP_HASH $line"
done
echo "CPP_HASH_COUNT $(wc -l < "$OUT/cpp_headers_before.txt" | tr -d ' ')"
echo "CPP_HASH_MANIFEST $(hash_one "$OUT/cpp_headers_before.txt")"
echo "CPLUS_STL_CPP $checks $pass $fail"
[ "$fail" -eq 0 ]
