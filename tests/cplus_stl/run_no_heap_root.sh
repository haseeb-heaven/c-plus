#!/bin/sh
# No-heap ROOT audit: the two shared primitives that used to own real heap
# fallbacks. Scans exactly stdlib/datastack.hp and stdlib/arena.hp for allocator
# CALL sites (cplus_alloc/cplus_release/malloc/calloc/realloc/free).
#
# Comments and quoted literals are stripped, and a match requires an opening
# parenthesis, so prose, identifiers such as stdlib_datastack_realloc and member
# names such as v.realloc are NOT hits. Detector self-tests run first: a clean
# fixture must produce zero hits, a fixture with six real calls must produce
# hits. No worktree file is changed.
#
# stdout: NO_HEAP_ROOT <files> <hits> <PASS|FAIL>
# stderr: notes, per-hit lines, self-test result
# exit 0 iff hits == 0 and both self-tests passed.
set -u

SCRIPT_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
ROOT=$(CDPATH= cd -- "$SCRIPT_DIR/../.." && pwd)
SRC_ROOT=${CPLUS_STL_SOURCE_ROOT:-}
[ -n "$SRC_ROOT" ] || SRC_ROOT=$ROOT
TMPBASE=${TMPDIR:-}
[ -n "$TMPBASE" ] || TMPBASE=/tmp
WORK=$TMPBASE/no_heap_root_audit_$$
mkdir -p "$WORK" || exit 2
trap 'rm -rf "$WORK"' EXIT HUP INT TERM

note() { echo "NO_HEAP_ROOT note $*" >&2; }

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
HITS='(^|[^A-Za-z0-9_])(cplus_alloc|cplus_release|malloc|calloc|realloc|free)[[:space:]]*\('
alloc_hits() { strip_noise "$1" | grep -En "$HITS" || : ; }

# --- detector self-tests --------------------------------------------------
cat > "$WORK/clean.hp" <<'EOF'
/* malloc calloc realloc free cplus_alloc cplus_release in a comment */
const char *s = "malloc(4) free(p) cplus_alloc(8)";
int stdlib_datastack_realloc_ok = 0;
int cplus_allocation_generation = 0;
struct t { int realloc; int free; } v;
EOF
if [ -n "$(alloc_hits "$WORK/clean.hp")" ]; then
  note 'SELFTEST FAIL: comment/string/identifier/member caused a false hit'
  echo 'NO_HEAP_ROOT 0 1 FAIL'
  exit 1
fi
cat > "$WORK/bad.hp" <<'EOF'
/* cplus_alloc(1) is only a comment */
void *a = cplus_alloc(8);
cplus_release(a);
void *b = malloc(4);
void *c = calloc(1, 4);
void *d = realloc(b, 8);
free(d);
EOF
seen=$(alloc_hits "$WORK/bad.hp" | wc -l | tr -d ' ')
if [ "$seen" -lt 6 ]; then
  note "SELFTEST FAIL: detector missed a real call (saw $seen of 6)"
  echo 'NO_HEAP_ROOT 0 1 FAIL'
  exit 1
fi
note 'SELFTEST OK: six real calls seen; comments, strings, identifiers and members ignored'

files=0
hits=0
status=PASS
for f in "$SRC_ROOT/stdlib/datastack.hp" "$SRC_ROOT/stdlib/arena.hp"; do
  [ -f "$f" ] || { note "missing: $f"; echo 'NO_HEAP_ROOT 0 1 FAIL'; exit 1; }
  files=$((files + 1))
  h=$(alloc_hits "$f")
  if [ -n "$h" ]; then
    n=$(echo "$h" | wc -l | tr -d ' ')
    hits=$((hits + n))
    status=FAIL
    echo "$h" | while IFS= read -r line; do
      echo "NO_HEAP_ROOT_HIT $f:$line" >&2
    done
  fi
done

echo "NO_HEAP_ROOT $files $hits $status"
[ "$hits" -eq 0 ]
