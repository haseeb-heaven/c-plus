#!/bin/sh
# Honest no-heap audit for the USER-FACING C+ modern STL headers only.
#
# Scope: stdlib/stl/*.hp and stdlib/cplus_stl/*.hp under SRC_ROOT.
# Excluded: *shim* basenames, third_party/, tests/out, .cp sources, and all
# non-header files.  Shared infrastructure (stdlib/datastack.hp,
# stdlib/arena.hp, stdlib/scoped_mem.hp) and vendored legacy C (stdlib/microui/)
# are NOT scanned here; their allocator hits are classified in
# docs/cplus/COMPATIBILITY_AND_MEMORY_MODEL.md instead.
#
# Comments and quoted literals are stripped before matching, and the pattern
# is word-bounded, so prose ("heap-free"), identifiers (stl_assoc_free_for,
# stdlib_datastack_realloc) and local names (free_slot) are not false hits.
# Only standalone call spellings of malloc/calloc/realloc/free/new/delete count.
#
# Prints exactly one summary line on stdout:
#   CPLUS_STL_NOHEAP_AUDIT <files> <hits> <status>
# Per-file hit lines and self-test notes go to stderr.  Exit 0 iff hits == 0.
set -u

SCRIPT_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
ROOT=$(CDPATH= cd -- "$SCRIPT_DIR/../.." && pwd)
SRC_ROOT=${CPLUS_STL_SOURCE_ROOT:-}
[ -n "$SRC_ROOT" ] || SRC_ROOT=$ROOT
SHIM_PATTERN=${CPLUS_STL_SHIM_PATTERN:-}
[ -n "$SHIM_PATTERN" ] || SHIM_PATTERN='*shim*'
TMPBASE=${TMPDIR:-}
[ -n "$TMPBASE" ] || TMPBASE=/tmp
WORK=$TMPBASE/cplus_stl_noheap_audit_$$
mkdir -p "$WORK" || exit 2
trap 'rm -rf "$WORK"' EXIT HUP INT TERM

note() { echo "CPLUS_STL_NOHEAP_AUDIT note $*" >&2; }

# Strip block comments, line comments and quoted literals.
strip_noise() {
  awk '
    BEGIN { block = 0; dq = sprintf("%c", 34); sq = sprintf("%c", 39); bs = sprintf("%c", 92) }
    {
      out = ""; i = 1; n = length($0)
      while (i <= n) {
        if (block) {
          if (substr($0, i, 2) == "*/") { block = 0; i += 2 } else i++
          continue
        }
        if (substr($0, i, 2) == "/*") { block = 1; i += 2; continue }
        if (substr($0, i, 2) == "//") break
        c = substr($0, i, 1)
        if (c == dq || c == sq) {
          q = c; i++
          while (i <= n) {
            e = substr($0, i, 1)
            if (e == bs) { i += 2; continue }
            i++
            if (e == q) break
          }
          out = out " "
          continue
        }
        out = out c; i++
      }
      print out
    }' "$1"
}
HITS='(^|[^A-Za-z0-9_])(malloc|calloc|realloc|free|new|delete)([^A-Za-z0-9_]|$)'
alloc_hits() { strip_noise "$1" | grep -En "$HITS" || : ; }

# --- detector self-tests: never pass vacuously -----------------------------
echo '/* malloc calloc realloc free new delete in a comment */' > "$WORK/clean.hp"
echo 'const char *s = "malloc and free and new";' >> "$WORK/clean.hp"
echo 'int stl_assoc_free_for = 0; int stdlib_datastack_realloc_ok = 0; int free_slot = 0;' >> "$WORK/clean.hp"
if [ -n "$(alloc_hits "$WORK/clean.hp")" ]; then
  note 'SELFTEST FAIL: comment/string/identifier caused a false hit'
  echo "CPLUS_STL_NOHEAP_AUDIT 0 0 FAIL"
  exit 1
fi
echo '/* malloc in a comment */' > "$WORK/bad.hp"
echo 'void *p = realloc(0, 8); free(p);' >> "$WORK/bad.hp"
if [ -z "$(alloc_hits "$WORK/bad.hp")" ]; then
  note 'SELFTEST FAIL: detector missed a real allocator call'
  echo "CPLUS_STL_NOHEAP_AUDIT 0 0 FAIL"
  exit 1
fi
note 'SELFTEST OK: real call seen; comments, strings and identifiers ignored'

# --- discover user-facing C+ modern headers, then apply exclusions ---------
raw=$WORK/headers.raw
: > "$raw"
for d in "$SRC_ROOT/stdlib/stl" "$SRC_ROOT/stdlib/cplus_stl"; do
  find "$d" -type f -name '*.hp' 2>/dev/null >> "$raw"
done
sort -u "$raw" > "$WORK/headers.sorted"

list=$WORK/headers.txt
: > "$list"
while IFS= read -r f; do
  [ -n "$f" ] || continue
  case "$f" in
    *third_party/*|*tests/out/*)
      note "excluded by path: $f"
      continue ;;
  esac
  base=$(basename -- "$f")
  case "$base" in
    $SHIM_PATTERN)
      note "excluded as shim: $f"
      continue ;;
  esac
  echo "$f" >> "$list"
done < "$WORK/headers.sorted"

if [ ! -s "$list" ]; then
  note 'FAIL: no user-facing C+ modern headers found'
  echo "CPLUS_STL_NOHEAP_AUDIT 0 0 FAIL"
  exit 1
fi

files=0
hits=0
status=PASS
while IFS= read -r f; do
  [ -n "$f" ] || continue
  files=$((files + 1))
  h=$(alloc_hits "$f")
  if [ -n "$h" ]; then
    n=$(echo "$h" | wc -l | tr -d ' ')
    hits=$((hits + n))
    status=FAIL
    echo "$h" | while IFS= read -r line; do
      echo "CPLUS_STL_NOHEAP_AUDIT_HIT $f:$line" >&2
    done
  fi
done < "$list"

echo "CPLUS_STL_NOHEAP_AUDIT $files $hits $status"
[ "$hits" -eq 0 ]
