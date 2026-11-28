#!/bin/sh
# No-heap gate for the C+ STL work.  Every new cplus/stl header and every
# examples/cplus_stl program must be free of allocator calls (malloc, calloc,
# realloc, free, new, delete and the C+ cplus_new/cplus_dealloc forms) outside
# the documented thin C ABI shim.  Comments and string/char literals are
# stripped before matching, and the detector self-tests prove it can still see
# a real call and ignore a comment-only mention.  POSIX sh; no Python.
# Prints: CPLUS_STL_NOHEAP <checks> <pass> <fail>
set -u

SCRIPT_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
ROOT=$(CDPATH= cd -- "$SCRIPT_DIR/../.." && pwd)
SRC_ROOT=${CPLUS_STL_SOURCE_ROOT:-$ROOT}
SHIM_PATTERN=${CPLUS_STL_SHIM_PATTERN:-*shim*}
WORK=${TMPDIR:-/tmp}/cplus_stl_noheap_$$
mkdir -p "$WORK" || exit 2
trap 'rm -rf "$WORK"' EXIT HUP INT TERM

checks=0; pass=0; fail=0
note() { echo "CPLUS_STL_NOHEAP note $*" >&2; }
ok() { checks=$((checks + 1)); pass=$((pass + 1)); echo "PASS $1"; }
bad() { checks=$((checks + 1)); fail=$((fail + 1)); echo "FAIL $1: $2" >&2; }

# Strip block comments, line comments and quoted literals so that prose about
# allocator calls cannot fail the gate and real code cannot hide in a comment.
strip_noise() {
  awk '
    BEGIN { block = 0 }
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
        if (c == "\"" || c == "\047") {
          q = c; i++
          while (i <= n) {
            e = substr($0, i, 1)
            if (e == "\\") { i += 2; continue }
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
HITS='(^|[^A-Za-z0-9_])(malloc|calloc|realloc|free|new|delete|cplus_new|cplus_dealloc)([^A-Za-z0-9_]|$)'
alloc_hits() { strip_noise "$1" | grep -En "$HITS" || : ; }

# --- detector self-tests: never let a broken pattern pass vacuously --------
cat > "$WORK/self_bad.cp" <<'EOF'
/* malloc(8) is only a comment here */
int p = malloc(8);
EOF
if [ -n "$(alloc_hits "$WORK/self_bad.cp")" ]; then
  ok "detector_selfcheck_real_call"
else
  bad "detector_selfcheck_real_call" "detector missed a real malloc call"
fi
cat > "$WORK/self_clean.cp" <<'EOF'
/* malloc calloc realloc free new delete cplus_new in a comment */
const char *s = "malloc and free and new";
int free_count = 0;
int cplus_new_count = 0;
EOF
if [ -z "$(alloc_hits "$WORK/self_clean.cp")" ]; then
  ok "detector_selfcheck_no_false_positive"
else
  bad "detector_selfcheck_no_false_positive" "comment/string caused a false hit"
  alloc_hits "$WORK/self_clean.cp" >&2
fi

# --- discover all NEW cplus/stl headers and cplus_stl examples -------------
hdr_list="$WORK/headers.txt"
: > "$hdr_list"
for d in "$SRC_ROOT/cplus/stl" "$SRC_ROOT/stdlib/cplus/stl" "$SRC_ROOT/stdlib/cplus_stl"; do
  find "$d" -type f \( -name '*.hp' -o -name '*.h' \) 2>/dev/null >> "$hdr_list"
done
sort -u "$hdr_list" > "$WORK/headers.sorted"
mv "$WORK/headers.sorted" "$hdr_list"

ex_list="$WORK/examples.txt"
: > "$ex_list"
find "$SRC_ROOT/examples/cplus_stl" -type f \
     \( -name '*.cp' -o -name '*.c' -o -name '*.h' -o -name '*.hp' \) \
     2>/dev/null >> "$ex_list"
sort -u "$ex_list" > "$WORK/examples.sorted"
mv "$WORK/examples.sorted" "$ex_list"

if [ -s "$hdr_list" ]; then
  ok "headers_found:$(wc -l < "$hdr_list" | tr -d ' ')"
else
  bad "headers_found" "no cplus/stl headers under $SRC_ROOT"
fi
if [ -s "$ex_list" ]; then
  ok "examples_found:$(wc -l < "$ex_list" | tr -d ' ')"
else
  bad "examples_found" "no examples/cplus_stl programs under $SRC_ROOT"
fi

# --- zero allocator calls outside the documented shim ---------------------
scanned=0
shims=0
cat "$hdr_list" "$ex_list" > "$WORK/all_files.txt"
while IFS= read -r f; do
  [ -n "$f" ] || continue
  base=$(basename -- "$f")
  case "$base" in
    $SHIM_PATTERN)
      shims=$((shims + 1))
      echo "CPLUS_STL_NOHEAP note shim excluded: $f" >&2
      alloc_hits "$f" | sed 's/^/  shim-hit: /' >&2 || :
      continue
      ;;
  esac
  scanned=$((scanned + 1))
  hits=$(alloc_hits "$f")
  if [ -z "$hits" ]; then
    ok "no_heap:$f"
  else
    bad "no_heap:$f" "allocator call outside shim"
    printf '%s\n' "$hits" >&2
  fi
done < "$WORK/all_files.txt"
echo "CPLUS_STL_NOHEAP_FILES scanned=$scanned shims=$shims"
echo "CPLUS_STL_NOHEAP $checks $pass $fail"
[ "$fail" -eq 0 ]
