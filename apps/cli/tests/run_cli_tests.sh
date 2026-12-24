#!/bin/sh
# End-to-end tests for the C+ CLI ports (bgrep, bfd, bdu).
# Compares real stdout bytes and exit codes on a real fixture tree.
#   CLI_BIN_DIR=build/cli    binaries to test (default)
set -u
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/../../.." && pwd)
BIN_DIR=${CLI_BIN_DIR:-"$ROOT/build/cli"}
WORK=${CLI_TEST_WORK:-"$ROOT/build/cli/tests/work"}
TMP="$ROOT/build/cli/tests/tmp"
pass=0
fail=0

fail_case() {
    fail=$((fail + 1))
    echo "FAIL $1: $2" >&2
}
pass_case() { pass=$((pass + 1)); }

if [ ! -x "$BIN_DIR/bgrep" ] || [ ! -x "$BIN_DIR/bfd" ] || [ ! -x "$BIN_DIR/bdu" ]; then
    echo "run_cli_tests: binaries missing under $BIN_DIR (run apps/cli/build.sh)" >&2
    exit 2
fi

rm -rf "$WORK" "$TMP"
mkdir -p "$WORK" "$TMP"
cp -R "$ROOT/apps/cli/tests/fixtures/tree/." "$WORK/"
cd "$WORK" || exit 2

printf 'alpha\0binary\n' > binary.dat
ln -s alpha.txt link.txt
printf 'hardlink\n' > hard1.txt
ln hard1.txt hard2.txt
printf '#!/bin/sh\necho hi\n' > script.sh
chmod +x script.sh
printf 'alpha\nexact\n' > exact.txt
printf 'Alpha\n' > smart.txt
mkdir -p cache
printf 'Signature: 8a477f597d28d172789f06886806bc55\n' > cache/CACHEDIR.TAG
printf 'x\n' > cache/x.txt
mkdir -p empty_dir
ln -s .. sub/loop
mkdir -p bdu_t/sub one
printf 'only\n' > one/only.txt
printf '123456789012' > bdu_t/a.txt
printf '123456' > bdu_t/sub/b.txt
printf '12345' > bdu_t/sub/c.txt
mkdir -p bdu_t_link
ln -s ../bdu_t/a.txt bdu_t_link/a_link

check_text() {
    name=$1; want_rc=$2; want=$3; shift 3
    "$@" >"$TMP/.out" 2>"$TMP/.err"
    rc=$?
    actual=$(cat "$TMP/.out")
    if [ "$rc" -ne "$want_rc" ]; then
        fail_case "$name" "exit $rc, want $want_rc (stderr: $(cat "$TMP/.err"))"
    elif [ "$actual" != "$want" ]; then
        fail_case "$name" "stdout differs (got: $(printf '%s' "$actual" | head -c 200))"
    else
        pass_case
    fi
}

check_sorted() {
    name=$1; want_rc=$2; want=$3; shift 3
    "$@" >"$TMP/.out" 2>"$TMP/.err"
    rc=$?
    actual=$(sort "$TMP/.out")
    if [ "$rc" -ne "$want_rc" ]; then
        fail_case "$name" "exit $rc, want $want_rc"
    elif [ "$actual" != "$want" ]; then
        fail_case "$name" "sorted stdout differs (got: $(printf '%s' "$actual" | head -c 200))"
    else
        pass_case
    fi
}

check_norm() {
    name=$1; want_rc=$2; norm=$3; want=$4; shift 4
    "$@" >"$TMP/.out" 2>"$TMP/.err"
    rc=$?
    actual=$(sed -E "$norm" <"$TMP/.out")
    if [ "$rc" -ne "$want_rc" ]; then
        fail_case "$name" "exit $rc, want $want_rc"
    elif [ "$actual" != "$want" ]; then
        fail_case "$name" "normalized stdout differs (got: $(printf '%s' "$actual" | head -c 200))"
    else
        pass_case
    fi
}

check_contains() {
    name=$1; want_rc=$2; needle=$3; shift 3
    "$@" >"$TMP/.out" 2>"$TMP/.err"
    rc=$?
    if [ "$rc" -ne "$want_rc" ]; then
        fail_case "$name" "exit $rc, want $want_rc"
    elif ! grep -F -- "$needle" "$TMP/.out" >/dev/null; then
        fail_case "$name" "stdout missing '$needle'"
    else
        pass_case
    fi
}

check_err() {
    name=$1; want_rc=$2; needle=$3; shift 3
    "$@" >"$TMP/.out" 2>"$TMP/.err"
    rc=$?
    if [ "$rc" -ne "$want_rc" ]; then
        fail_case "$name" "exit $rc, want $want_rc"
    elif ! grep -F -- "$needle" "$TMP/.err" >/dev/null; then
        fail_case "$name" "stderr missing '$needle' (got: $(cat "$TMP/.err"))"
    else
        pass_case
    fi
}

check_bytes() {
    name=$1; want_rc=$2; expected=$3; shift 3
    "$@" >"$TMP/.out" 2>"$TMP/.err"
    rc=$?
    printf '%b' "$expected" >"$TMP/.want"
    if [ "$rc" -ne "$want_rc" ]; then
        fail_case "$name" "exit $rc, want $want_rc"
    elif ! cmp -s "$TMP/.want" "$TMP/.out"; then
        fail_case "$name" "raw stdout differs"
    else
        pass_case
    fi
}

BG="$BIN_DIR/bgrep"
BF="$BIN_DIR/bfd"
BD="$BIN_DIR/bdu"

# ---------------- bgrep ----------------
check_text "bgrep literal single file" 0 "alpha one
alpha alpha
last alpha" "$BG" alpha alpha.txt
check_text "bgrep -n" 0 "1:alpha one
3:alpha alpha
5:last alpha" "$BG" -n alpha alpha.txt
check_text "bgrep -i" 0 "1:alpha one
2:two ALPHA
3:alpha alpha
5:last alpha" "$BG" -i -n alpha alpha.txt
check_text "bgrep -S smart case" 0 "1:Alpha" "$BG" -S -n alpha smart.txt
check_text "bgrep case-sensitive default" 1 "" "$BG" alpha smart.txt
check_text "bgrep -w" 0 "1:alpha one
3:alpha alpha
5:last alpha" "$BG" -w -n alpha alpha.txt
check_text "bgrep -x" 0 "1:alpha" "$BG" -x -n alpha exact.txt
check_text "bgrep -v" 0 "2:two ALPHA
4:beta" "$BG" -v -n alpha alpha.txt
check_text "bgrep -c single" 0 "3" "$BG" -c alpha alpha.txt
check_text "bgrep -l single" 0 "alpha.txt" "$BG" -l alpha alpha.txt
check_text "bgrep --files-without-match" 0 "sub/deep/log.log" "$BG" --files-without-match alpha sub/deep/log.log
check_text "bgrep -o" 0 "1:alpha
3:alpha
3:alpha
5:alpha" "$BG" -o -n alpha alpha.txt
check_text "bgrep --column" 0 "1:1:alpha one
3:1:alpha alpha
5:6:last alpha" "$BG" --column alpha alpha.txt
check_text "bgrep --vimgrep" 0 "alpha.txt:1:1:alpha one
alpha.txt:3:1:alpha alpha
alpha.txt:3:7:alpha alpha
alpha.txt:5:6:last alpha" "$BG" --vimgrep alpha alpha.txt
check_text "bgrep -C 1" 0 "3-alpha alpha
4:beta
5-last alpha" "$BG" -C 1 -n beta alpha.txt
check_text "bgrep -A 1" 0 "1:alpha one
2-two ALPHA
3:alpha alpha
4-beta
5:last alpha" "$BG" -A 1 -n alpha alpha.txt
check_text "bgrep -B 1" 0 "3-alpha alpha
4:beta" "$BG" -B 1 -n beta alpha.txt
check_text "bgrep -m 1" 0 "1:alpha one" "$BG" -m 1 -n alpha alpha.txt
check_text "bgrep -F literal" 0 "1:alpha one
3:alpha alpha
5:last alpha" "$BG" -F -n alpha alpha.txt
check_text "bgrep -e multiple" 0 "1:alpha one
3:alpha alpha
4:beta
5:last alpha" "$BG" -e alpha -e beta -n alpha.txt
check_contains "bgrep -f pattern file" 0 "alpha one" sh -c "printf 'alpha\\n' > '$TMP/pats.txt'; '$BG' -f '$TMP/pats.txt' -n alpha.txt"
check_sorted "bgrep --files default" 0 "./alpha.txt
./bdu_t/a.txt
./bdu_t/sub/b.txt
./bdu_t/sub/c.txt
./binary.dat
./cache/CACHEDIR.TAG
./cache/x.txt
./empty.txt
./exact.txt
./hard1.txt
./hard2.txt
./one/only.txt
./script.sh
./smart.txt
./sub/deep/log.log
./sub/notes.md" "$BG" --files .
check_sorted "bgrep --files --no-ignore" 0 "./alpha.txt
./bdu_t/a.txt
./bdu_t/sub/b.txt
./bdu_t/sub/c.txt
./binary.dat
./cache/CACHEDIR.TAG
./cache/x.txt
./empty.txt
./exact.txt
./hard1.txt
./hard2.txt
./ignored.txt
./one/only.txt
./script.sh
./smart.txt
./sub/deep/log.log
./sub/notes.md" "$BG" --no-ignore --files .
check_sorted "bgrep -t txt --files" 0 "./alpha.txt
./bdu_t/a.txt
./bdu_t/sub/b.txt
./bdu_t/sub/c.txt
./cache/x.txt
./empty.txt
./exact.txt
./hard1.txt
./hard2.txt
./one/only.txt
./smart.txt" "$BG" --files -t txt .
check_sorted "bgrep -T txt --files filtered" 0 "./binary.dat
./cache/CACHEDIR.TAG
./script.sh
./sub/deep/log.log
./sub/notes.md" "$BG" --files -T txt .
check_sorted "bgrep -g include" 0 "./sub/notes.md" "$BG" --files -g '*.md' .
check_sorted "bgrep -g exclude" 0 "./binary.dat
./cache/CACHEDIR.TAG
./script.sh
./sub/deep/log.log
./sub/notes.md" "$BG" --files -g '!*.txt' .
check_contains "bgrep --hidden" 0 "./.gitignore" "$BG" --hidden --files .
check_contains "bgrep -u" 0 "./ignored.txt" "$BG" -u --files .
check_contains "bgrep --type-list" 0 "txt: *.txt" "$BG" --type-list
check_text "bgrep stdin" 0 "2:bb" sh -c "printf 'aa\\nbb\\n' | '$BG' -n bb"
check_contains "bgrep --help" 0 "usage: bgrep" "$BG" --help
check_contains "bgrep --version" 0 "bgrep 0.1.9 (C+ port)" "$BG" --version
check_text "bgrep -- separator" 0 "alpha one
alpha alpha
last alpha" "$BG" -- alpha alpha.txt
check_text "bgrep binary skipped" 1 "" "$BG" alpha binary.dat
check_bytes "bgrep binary -a" 0 "alpha\000binary\n" "$BG" -a alpha binary.dat
check_err "bgrep missing path" 2 "No such file or directory" "$BG" alpha does_not_exist
check_err "bgrep invalid regex" 2 "invalid regular expression" "$BG" '[' alpha.txt
check_err "bgrep bad flag" 2 "unrecognized flag" "$BG" --bogus alpha alpha.txt
check_err "bgrep no pattern" 2 "no pattern" "$BG"
check_err "bgrep -o -v" 2 "--only-matching" "$BG" -o -v alpha alpha.txt
check_err "bgrep unknown type" 2 "unknown type" "$BG" -t nope --files .
check_text "bgrep -N" 0 "alpha.txt:alpha one
alpha.txt:alpha alpha
alpha.txt:last alpha" "$BG" -N alpha alpha.txt -H
check_text "bgrep -I" 0 "alpha one
alpha alpha
last alpha" "$BG" -I alpha alpha.txt -H

# ---------------- bfd ----------------
check_sorted "bfd default literal sub" 0 "sub/notes.md" "$BF" notes sub -t f --no-ignore
check_sorted "bfd regex default" 0 "alpha.txt
empty.txt
exact.txt
hard1.txt
hard2.txt
smart.txt" "$BF" '\.txt$' -t f -d 1
check_sorted "bfd -F literal" 0 "alpha.txt" "$BF" -F alpha.txt -t f -d 1
check_sorted "bfd -e txt" 0 "alpha.txt
bdu_t/a.txt
bdu_t/sub/b.txt
bdu_t/sub/c.txt
cache/x.txt
empty.txt
exact.txt
hard1.txt
hard2.txt
link.txt
one/only.txt
smart.txt" "$BF" -e txt
check_sorted "bfd -t d" 0 "bdu_t/
bdu_t/sub/
bdu_t_link/
cache/
empty_dir/
one/
sub/
sub/deep/" "$BF" -t d
check_sorted "bfd -t l" 0 "bdu_t_link/a_link
link.txt
sub/loop" "$BF" -t l
check_sorted "bfd -t x" 0 "script.sh" "$BF" -t x
check_sorted "bfd -t e" 0 "empty.txt
empty_dir/" "$BF" -t e
check_sorted "bfd -H -I -t f bdu_t" 0 "bdu_t/a.txt
bdu_t/sub/b.txt
bdu_t/sub/c.txt" "$BF" '' bdu_t -H -I -t f
check_sorted "bfd -E exclude" 0 "alpha.txt
bdu_t/a.txt
binary.dat
cache/CACHEDIR.TAG
cache/x.txt
empty.txt
exact.txt
hard1.txt
hard2.txt
one/only.txt
script.sh
smart.txt" "$BF" -E '*.md' -t f -d 2
check_sorted "bfd -d 1" 0 "alpha.txt
binary.dat
empty.txt
exact.txt
hard1.txt
hard2.txt
script.sh
smart.txt" "$BF" -d 1 -t f
check_sorted "bfd --min-depth 2" 0 "bdu_t/a.txt
cache/CACHEDIR.TAG
cache/x.txt
one/only.txt
sub/notes.md" "$BF" --min-depth 2 -t f -d 2
check_sorted "bfd --exact-depth 1" 0 "alpha.txt
binary.dat
empty.txt
exact.txt
hard1.txt
hard2.txt
script.sh
smart.txt" "$BF" --exact-depth 1 -t f
check_sorted "bfd -S +40b" 0 "alpha.txt
cache/CACHEDIR.TAG" "$BF" -S +40b -t f
check_sorted "bfd -S -20b" 0 "binary.dat
empty.txt
exact.txt
hard1.txt
hard2.txt
script.sh
smart.txt" "$BF" -S -20b -t f -d 1
check_sorted "bfd --changed-within 1y" 0 "alpha.txt
binary.dat
empty.txt
exact.txt
hard1.txt
hard2.txt
script.sh
smart.txt" "$BF" --changed-within 1y -t f -d 1
check_sorted "bfd --changed-before 1y" 0 "" "$BF" --changed-before 1y -t f -d 1
check_sorted "bfd -p full path" 0 "bdu_t/sub/b.txt
bdu_t/sub/c.txt
sub/deep/log.log
sub/notes.md" "$BF" -p 'sub/' -t f -d 3
check_sorted "bfd -i ignore case" 0 "alpha.txt" "$BF" -i 'ALPHA\.TXT' -d 1 -t f
check_sorted "bfd -g glob" 0 "sub/notes.md" "$BF" -g '*.md' -t f
check_sorted "bfd --no-ignore" 0 "alpha.txt
bdu_t/a.txt
bdu_t/sub/b.txt
bdu_t/sub/c.txt
binary.dat
cache/CACHEDIR.TAG
cache/x.txt
empty.txt
exact.txt
hard1.txt
hard2.txt
ignored.txt
one/only.txt
script.sh
smart.txt
sub/deep/log.log
sub/notes.md" "$BF" -I -t f
check_bytes "bfd -0" 0 "one/only.txt\000" "$BF" -0 -t f '' one
check_contains "bfd -a absolute" 0 "/alpha.txt" "$BF" -a -t f -d 1
check_text "bfd -q match" 0 "" "$BF" -q alpha.txt -t f -d 1
check_text "bfd -q no match" 1 "" "$BF" -q no_such_file -t f
check_text "bfd --max-results 1" 0 "alpha.txt" "$BF" --max-results 1 -t f
check_text "bfd -1" 0 "alpha.txt" "$BF" -1 -t f
check_err "bfd --show-errors" 1 "No such file or directory" "$BF" --show-errors x /nonexistent
check_text "bfd missing root" 1 "" "$BF" x /nonexistent
check_err "bfd bad flag" 2 "unsupported or unknown option" "$BF" --bogus
check_text "bfd -j accepted" 0 "alpha.txt" "$BF" -j 1 -1 -t f
check_sorted "bfd --hidden" 0 ".gitignore
.hidden/secret.txt
alpha.txt
bdu_t/a.txt
bdu_t/sub/b.txt
bdu_t/sub/c.txt
binary.dat
cache/CACHEDIR.TAG
cache/x.txt
empty.txt
exact.txt
hard1.txt
hard2.txt
one/only.txt
script.sh
smart.txt
sub/deep/log.log
sub/notes.md" "$BF" -H -t f
check_contains "bfd -u" 0 "ignored.txt" "$BF" -u -t f
check_sorted "bfd -L follow loop" 0 "alpha.txt" "$BF" '' alpha.txt -L -d 1 -t f
check_text "bfd --version" 0 "bfd 0.1.5 (C+ port)" "$BF" --version
check_contains "bfd --help" 0 "usage: bfd" "$BF" --help
check_text "bfd -- separator" 0 "alpha.txt" "$BF" -- alpha.txt

# ---------------- bdu ----------------
check_text "bdu -a -s" 0 "1	bdu_t" "$BD" -a -s bdu_t
check_text "bdu -b -s" 0 "23	bdu_t" "$BD" -b -s bdu_t
check_text "bdu -a -h -s" 0 "23	bdu_t" "$BD" -a -h -s bdu_t
check_text "bdu -a -B 1 -s" 0 "23	bdu_t" "$BD" -a -B 1 -s bdu_t
check_text "bdu -a -k -s" 0 "1	bdu_t" "$BD" -a -k -s bdu_t
check_text "bdu -a -m -s" 0 "1	bdu_t" "$BD" -a -m -s bdu_t
check_text "bdu -a -s -c" 0 "1	bdu_t
1	total" "$BD" -a -s -c bdu_t
check_text "bdu -a --paths-only top 2" 0 "bdu_t/a.txt
bdu_t/sub" "$BD" -a --paths-only --top 2 bdu_t
check_text "bdu --sort name" 0 "bdu_t/a.txt
bdu_t/sub
bdu_t/sub/b.txt" "$BD" -a --paths-only --top 3 --sort name bdu_t
check_text "bdu --sort count" 0 "bdu_t/sub
bdu_t/a.txt
bdu_t/sub/b.txt" "$BD" -a --paths-only --top 3 --sort count bdu_t
check_bytes "bdu -0" 0 "bdu_t/a.txt\000bdu_t/sub\000" "$BD" -a -0 --top 2 bdu_t
check_text "bdu --min-bytes" 0 "bdu_t/a.txt
bdu_t/sub
bdu_t/sub/b.txt" "$BD" -a --paths-only --min-bytes 6 bdu_t
check_text "bdu -t negative" 0 "bdu_t/sub/c.txt" "$BD" -a --paths-only -t -5 bdu_t
check_text "bdu -d 1 paths" 0 "bdu_t/a.txt
bdu_t/sub" "$BD" -a --paths-only -d 1 bdu_t
check_text "bdu --exclude" 0 "0	bdu_t" "$BD" -a -E '*.txt' -s bdu_t
check_text "bdu -a -S -B 1 -s" 0 "12	bdu_t" "$BD" -a -S -B 1 -s bdu_t
check_text "bdu --inodes -s" 0 "5	bdu_t" "$BD" --inodes -s bdu_t
check_contains "bdu --time" 0 "bdu_t" "$BD" --time -s -a bdu_t
check_text "bdu hardlink dedup" 0 "9	hard1.txt" "$BD" -b -s --min-bytes 1 hard1.txt hard2.txt
check_text "bdu -l count links" 0 "9	hard1.txt
9	hard2.txt" "$BD" -b -s -l hard1.txt hard2.txt
check_text "bdu -H follow arg" 0 "14	bdu_t_link" "$BD" -b -s -H bdu_t_link
check_text "bdu -L follow inner" 0 "12	bdu_t_link" "$BD" -b -s -L bdu_t_link
check_contains "bdu -L loop terminates" 0 "sub" "$BD" -a -s -L sub
check_contains "bdu --exclude-caches" 0 "0	cache" "$BD" -a --exclude-caches -s cache
check_contains "bdu --exclude-caches off" 0 "cache" "$BD" -a -s cache
check_err "bdu missing path" 1 "No such file or directory" "$BD" does_not_exist
check_err "bdu bad flag" 2 "unexpected argument" "$BD" --bogus
check_err "bdu unsupported tree" 2 "unexpected argument" "$BD" --tree
check_text "bdu --version" 0 "bdu 0.1.3 (C+ port)" "$BD" --version
check_contains "bdu --help" 0 "usage: bdu" "$BD" --help
check_norm "bdu ranked" 0 's/scan=[0-9]+ms/scan=0ms/' "bdu: bdu_t  total=23 B (apparent; disk=12.0 KiB)  files=3 symlinks=0 dirs=2 errors=0 scan=0ms

Largest directories:
        11 B    47.8%  [█████       ]  bdu_t/sub/ (2)

Largest files:
        12 B    52.2%  [██████      ]  bdu_t/a.txt
         6 B    26.1%  [███         ]  bdu_t/sub/b.txt
         5 B    21.7%  [██          ]  bdu_t/sub/c.txt" "$BD" -a bdu_t

# ---------------- extended coverage cases ----------------
mkdir -p special
mkfifo special/pipe
python3 -c 'import socket; s=socket.socket(socket.AF_UNIX); s.bind("special/sock"); s.close()'
printf 'first alpha\nsecond\nlast alpha' > special/nonl.txt

# bgrep extended
check_text "bgrep -s explicit" 0 "2:two ALPHA" "$BG" -s -n ALPHA alpha.txt
check_text "bgrep --no-heading" 0 "alpha one
alpha alpha
last alpha" "$BG" --no-heading alpha alpha.txt
check_text "bgrep -q match" 0 "" "$BG" -q alpha alpha.txt
check_text "bgrep -q no match" 1 "" "$BG" -q zzz alpha.txt
check_text "bgrep -c nonl" 0 "2" "$BG" -c alpha special/nonl.txt
printf 'alpha\nbeta\n' > "$TMP/pats2.txt"
check_text "bgrep -f multiple patterns" 0 "1:alpha one
3:alpha alpha
4:beta
5:last alpha" "$BG" -f "$TMP/pats2.txt" -n alpha.txt
check_err "bgrep -e needs value" 2 "needs a value" "$BG" -e
check_err "bgrep -f missing file" 2 "cannot read pattern file" "$BG" -f "$TMP/nope.pat" alpha.txt
check_err "bgrep -T unknown type" 2 "unknown type" "$BG" -T nope --files .
check_text "bgrep -A bad numeric" 2 "" "$BG" -A x alpha alpha.txt
check_text "bgrep -m bad numeric" 2 "" "$BG" -m x alpha alpha.txt
check_err "bgrep -e invalid regex" 2 "invalid regular expression" "$BG" -e '[' alpha.txt

# bfd extended
check_text "bfd -s case" 0 "alpha.txt" "$BF" -s 'alpha\.txt' -t f -d 1
check_text "bfd --exact" 0 "alpha.txt" "$BF" --exact alpha.txt -d 1 -t f
check_text "bfd --regex" 0 "alpha.txt" "$BF" --regex '^alpha' -d 1 -t f
check_text "bfd --literal" 0 "alpha.txt" "$BF" --literal alpha.txt -d 1 -t f
check_text "bfd --fixed-strings" 0 "alpha.txt" "$BF" --fixed-strings alpha.txt -d 1 -t f
check_sorted "bfd -e dot" 0 "alpha.txt
empty.txt
exact.txt
hard1.txt
hard2.txt
smart.txt" "$BF" -e .txt -t f -d 1
check_text "bfd --relative-path" 0 "alpha.txt" "$BF" -a --relative-path alpha -t f -d 1
check_text "bfd exact size" 0 "alpha.txt" "$BF" -S 48b -t f
check_sorted "bfd multiple sizes" 0 "cache/CACHEDIR.TAG" "$BF" -S +40b -S -46b -t f
check_text "bfd --has-results" 0 "" "$BF" --has-results alpha -t f -d 1
for unit in 60s 30min 24h 1d 7w 1mo 1y; do
    check_contains "bfd --changed-within $unit" 0 "alpha.txt" "$BF" --changed-within "$unit" -t f -d 1
done
check_text "bfd bad -S" 2 "" "$BF" -S nope
check_text "bfd bad -t" 2 "" "$BF" -t nope
check_text "bfd bad -d" 2 "" "$BF" -d abc
check_text "bfd bad --min-depth" 2 "" "$BF" --min-depth abc
check_text "bfd bad --exact-depth" 2 "" "$BF" --exact-depth abc
check_text "bfd bad -j" 2 "" "$BF" -j abc
check_text "bfd bad --max-results" 2 "" "$BF" --max-results 0
check_text "bfd bad changed-within" 2 "" "$BF" --changed-within nope
check_text "bfd bad changed-before" 2 "" "$BF" --changed-before nope
check_text "bfd missing value" 2 "" "$BF" -e
check_text "bfd invalid regex" 2 "" "$BF" '[' alpha.txt
check_text "bfd -t pipe" 0 "special/pipe" "$BF" '' special -t p
check_text "bfd -t socket" 0 "special/sock" "$BF" '' special -t s
check_contains "bfd -t fifo alias" 0 "special/pipe" "$BF" '' special -t fifo
check_text "bfd -t file alias" 0 "one/only.txt" "$BF" '' one -t file
check_contains "bfd -t directory alias" 0 "sub/deep/" "$BF" '' sub -t directory
check_text "bfd --no-follow" 0 "bdu_t_link/a_link" "$BF" '' bdu_t_link -t l -d 1 --no-follow
mkdir -p special/noaccess
chmod 000 special/noaccess
check_err "bfd --show-errors unreadable dir" 1 "Permission denied" "$BF" --show-errors x special/noaccess
chmod 755 special/noaccess

# bdu extended
check_contains "bdu --json root" 0 '"root":"bdu_t"' "$BD" -a --json --top 2 bdu_t
check_contains "bdu --json entries" 0 '"entries":[' "$BD" -a --json --top 2 bdu_t
check_contains "bdu --json empty" 0 '"total_entries":0' "$BD" -a --json empty_dir
check_contains "bdu --flat heading" 0 "Top entries:" "$BD" -a --flat --top 2 bdu_t
check_contains "bdu --flat entry" 0 "bdu_t/sub/ (2)" "$BD" -a --flat --top 2 bdu_t
check_text "bdu --si" 0 "23	bdu_t" "$BD" -a -h --si -s bdu_t
check_text "bdu --exclude-kernfs" 0 "1	bdu_t" "$BD" -a --exclude-kernfs -s bdu_t
check_text "bdu --no-tui" 0 "1	bdu_t" "$BD" -a --no-tui -s bdu_t
check_text "bdu -r" 0 "1	bdu_t" "$BD" -a -r -s bdu_t
check_text "bdu -x" 0 "1	bdu_t" "$BD" -a -x -s bdu_t
check_text "bdu -P" 0 "1	bdu_t" "$BD" -a -P -s bdu_t
check_text "bdu --block-size" 0 "3	bdu_t" "$BD" -a --block-size 10 -s bdu_t
check_text "bdu file root" 0 "1	alpha.txt" "$BD" -a -s alpha.txt
check_contains "bdu -t positive" 0 "bdu_t/sub" "$BD" -a --paths-only -t 6 bdu_t
check_err "bdu bad --sort" 2 "invalid option value" "$BD" --sort bogus -s bdu_t
check_err "bdu bad --top" 2 "invalid option value" "$BD" --top abc bdu_t
check_err "bdu bad -d" 2 "invalid option value" "$BD" -d abc bdu_t
check_err "bdu bad --min-bytes" 2 "invalid option value" "$BD" --min-bytes abc bdu_t
check_err "bdu bad -B" 2 "invalid option value" "$BD" -B abc bdu_t
check_err "bdu bad -t" 2 "invalid option value" "$BD" -t abc bdu_t
check_err "bdu bad --block-size" 2 "invalid option value" "$BD" --block-size=abc bdu_t

echo "CLI_TOOL_TESTS $((pass + fail)) $pass $fail"
[ "$fail" -eq 0 ]
