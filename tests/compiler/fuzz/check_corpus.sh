#!/bin/sh
# Replay the retained fuzz corpus against the compiler under test.
#
# Every retained file under corpus/ is an input that once made the frontend
# loop forever or crash.  The contract this script enforces is only that the
# compiler *terminates with its own verdict*: exit status 0 (accepted) or 1
# (diagnostics).  A timeout or a signal is a regression — those are exactly the
# two failure modes the corpus was retained from.
#
# Usage: CPLUS_BIN=/path/to/c+ sh tests/compiler/fuzz/check_corpus.sh
#
# Environment:
#   CPLUS_BIN             compiler under test (default <repo>/build/c+)
#   FUZZ_CORPUS_TIMEOUT   per-file wall-clock limit in seconds (default 60)
set -u

HERE=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
ROOT=$(CDPATH= cd -- "$HERE/../../.." && pwd)
CPLUS=${CPLUS_BIN:-"$ROOT/build/c+"}
LIMIT=${FUZZ_CORPUS_TIMEOUT:-60}

if [ ! -x "$CPLUS" ]; then
  echo "error: C+ compiler not found at $CPLUS (set CPLUS_BIN)" >&2
  exit 1
fi
if [ ! -d "$HERE/corpus" ]; then
  echo "error: corpus directory missing: $HERE/corpus" >&2
  exit 1
fi

TMP=$(mktemp -d "${TMPDIR:-/tmp}/cplus_corpus.XXXXXX") || exit 1
trap 'rm -rf "$TMP"' EXIT INT TERM

# POSIX-sh bounded execution: `timeout(1)` is not on every CI image, so the
# watchdog is a background sleep that kills the compiler and records why.
run_bounded() {
  _log=$1
  shift
  rm -f "$TMP/killed"
  "$@" >"$_log" 2>&1 &
  _pid=$!
  ( sleep "$LIMIT"; : >"$TMP/killed"; kill -9 "$_pid" 2>/dev/null ) >/dev/null 2>&1 &
  _watch=$!
  wait "$_pid" 2>/dev/null
  _rc=$?
  kill "$_watch" 2>/dev/null
  wait "$_watch" 2>/dev/null
  if [ -e "$TMP/killed" ]; then
    return 124
  fi
  return $_rc
}

count=0
failed=0
failed_list=

for src in "$HERE"/corpus/*; do
  [ -f "$src" ] || continue
  name=$(basename "$src")
  count=$((count + 1))
  log="$TMP/$name.log"
  run_bounded "$log" "$CPLUS" -fsyntax-only "$src"
  rc=$?
  case $rc in
    0|1)
      printf '  ok    %s (exit %d)\n' "$name" "$rc"
      ;;
    124)
      failed=$((failed + 1))
      failed_list="$failed_list
  - $name: still running after ${LIMIT}s (hang)"
      printf '  FAIL  %s (hang: killed after %ss)\n' "$name" "$LIMIT"
      ;;
    *)
      failed=$((failed + 1))
      failed_list="$failed_list
  - $name: exit $rc (crash or unexpected status)"
      printf '  FAIL  %s (exit %d)\n' "$name" "$rc"
      ;;
  esac
done

echo ""
echo "fuzz corpus: $count replayed, $((count - failed)) terminated cleanly, $failed failed"
if [ "$count" -eq 0 ]; then
  echo "error: no corpus files found under $HERE/corpus" >&2
  exit 1
fi
if [ "$failed" -ne 0 ]; then
  printf 'failures:%s\n' "$failed_list"
  exit 1
fi
exit 0
