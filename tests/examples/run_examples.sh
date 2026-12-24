#!/bin/sh
# End-to-end check for the CLI examples under examples/ (stdlibs, safelibs and
# the standalone C+ STL memory-policy walkthrough).  Each source is built with
# the current compiler in modern C+ (--default) mode, executed with bounded
# stdin, and its stdout is checked against expected text.
# Prints: EXAMPLES_CLI <cases> <pass> <fail>.  POSIX sh only.
set -u

HERE=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
ROOT=$(CDPATH= cd -- "$HERE/../.." && pwd)
CPLUS=${CPLUS_BIN:-"$ROOT/build/c+"}
cd "$ROOT" || exit 2
[ -x "$CPLUS" ] || { echo "EXAMPLES_CLI FAIL compiler not found: $CPLUS"; exit 1; }

WORK=${TMPDIR:-/tmp}/cplus_examples_$$
mkdir -p "$WORK" || exit 2
trap 'rm -rf "$WORK"' EXIT HUP INT TERM

. "$ROOT/examples/bounded.sh"

cases=0; pass=0; fail=0
check() { cases=$((cases + 1)); if [ "$1" = ok ]; then pass=$((pass + 1)); else fail=$((fail + 1)); echo "EXAMPLES_CLI FAIL $2"; fi; }

run_example() { # source stdin expected-line...
    src=$1; input=$2; shift 2
    name=$(basename "$src" .cp)
    bin="$WORK/$name"
    if ! "$CPLUS" build "$src" --default --no-werror --sanitize=none -I. \
            -o "$bin" >"$WORK/$name.build.log" 2>&1; then
        check no "build-$name"; tail -4 "$WORK/$name.build.log" >&2
        return
    fi
    check ok "build-$name"
    if ! (cd "$WORK" && printf '%s' "$input" | bounded 20 "$bin" \
            >"$WORK/$name.out" 2>"$WORK/$name.err"); then
        check no "run-$name"; tail -4 "$WORK/$name.err" >&2
        return
    fi
    check ok "run-$name"
    local_ok=ok
    for expect in "$@"; do
        if ! grep -qF -- "$expect" "$WORK/$name.out"; then
            local_ok=no
            echo "EXAMPLES_CLI note $name missing: $expect" >&2
        fi
    done
    check "$local_ok" "output-$name"
}

STDIN='42
7
hello C+
'
run_example examples/stdlibs/example_001_print_scan.cp "$STDIN" \
    'scan read: 42' 'read_int read: 7'
run_example examples/stdlibs/example_002_arrays.cp "" \
    'Length is 5' 'Array is [10, 20, 30, 0, 0]'
run_example examples/stdlibs/example_003_vectors.cp "" \
    'Popped 30, remaining=[10, 20]'
run_example examples/stdlibs/example_004_strings.cp "" \
    'Greeting: Hello, C+! (length 10)'
run_example examples/stdlibs/example_005_deque_list.cp "" \
    'Deque: [10, 20, 30]' 'List len=2 front=50 back=100'
run_example examples/stdlibs/example_006_stack_queue.cp "" \
    'Stack top=2 pop=2' 'Queue front=10 pop=10'
run_example examples/stdlibs/example_007_maps_sets.cp "" \
    'User 1=95, has tag 10=true, fast[7]=777'
run_example examples/stdlibs/example_008_try_catch.cp "" \
    'Caught exception (code 101)'
run_example examples/stdlibs/example_009_raii_scope.cp "" \
    'Inner scope cleaned up deterministically'
run_example examples/stdlibs/example_010_text_io_files.cp "$STDIN" \
    'scan=42' "read_line='hello C+'" 'split=3' 'file bytes=18'
run_example examples/stdlibs/example_011_language_tour.cp "" \
    'counter=15 twice=30' 'Counter drop value=15'

run_example examples/safelibs/example_001_alloc_s.cp "" \
    'Allocated 4 ints (16 bytes)' 'Grown to 24 bytes, last=60'
run_example examples/safelibs/example_002_memory_s.cp "" \
    'dst[0]=1 dst[2]=1 dst[5]=4'
run_example examples/safelibs/example_003_string_s.cp "" \
    "buf='Hello, SafeLibs!' len=16"
run_example examples/safelibs/example_004_format_s.cp "" \
    'Formatted (19 bytes): item=widget count=7'
run_example examples/safelibs/example_005_file_io_s.cp "" \
    'Read: SafeLibs file I/O ok'
run_example examples/safelibs/example_006_safe_c_dropin.cp "" \
    "buf='Drop-in safe C' tracked_bytes=32"

run_example examples/cplus_stl/memory_allocators_crud.cp "" \
    '== default (managed heap) ==' 'create [1, 2, 3, 4]'

echo "EXAMPLES_CLI $cases $pass $fail"
[ "$fail" -eq 0 ]
