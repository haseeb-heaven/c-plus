#!/bin/sh
# Run every C+ example in its deterministic proof mode and record the result.
#
#   sh examples/apps/run.sh            # run all, capture screenshots
#   sh examples/apps/run.sh snake_gui  # run one
#
# GUI apps use the headless SDL/raylib proof hooks so the screenshots are
# reproducible and need no display.  Every proof prints a machine-readable
# line (IMAGE_PROOF, AUDIO_PROOF, ...); this script fails if a line is missing
# or the process exits non-zero.
set -eu

HERE=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
OUT="$HERE/out"
PROOF="$OUT/proof.txt"
mkdir -p "$OUT"
: >"$PROOF"

pass=0
fail=0

record() { # name expected-prefix command...
    name=$1
    prefix=$2
    shift 2
    log="$OUT/$name.run.log"
    if "$@" >"$log" 2>&1 && grep -q "$prefix" "$log"; then
        echo "PASS  $name  $(grep "$prefix" "$log" | tr '\n' ' ')" | tee -a "$PROOF"
        pass=$((pass + 1))
    else
        echo "FAIL  $name  (see $log)" | tee -a "$PROOF"
        fail=$((fail + 1))
    fi
}

run_cli() { # name source-input
    name=$1
    input=$2
    printf '%s\n' "$input" | "$OUT/$name"
}

[ -x "$OUT/image_proof" ] || {
    echo "error: examples not built; run: sh examples/apps/build.sh" >&2
    exit 1
}

record image_proof IMAGE_PROOF "$OUT/image_proof"
record text_proof TEXT_PROOF "$OUT/text_proof"
record audio_proof AUDIO_PROOF "$OUT/audio_proof"
record video_proof VIDEO_PROOF "$OUT/video_proof"
record calculator_cli CALCULATOR_CLI \
    env CPLUS_PROOF=1 "$OUT/calculator_cli"
record calculator_tui CALCULATOR_TUI \
    env CPLUS_PROOF=1 "$OUT/calculator_tui"
record tic_tac_toe_cli TIC_TAC_TOE \
    env CPLUS_PROOF=1 "$OUT/tic_tac_toe_cli"

# GUI proofs: dummy video driver, deterministic frames, screenshot on exit.
if [ -x "$OUT/calculator_gui" ]; then
    record calculator_gui CALCULATOR_GUI \
        env GUI_PROOF=1 SDL_VIDEODRIVER=dummy "$OUT/calculator_gui"
fi
if [ -x "$OUT/snake_gui" ]; then
    record snake_gui SNAKE_GUI \
        env GUI_PROOF=1 SDL_VIDEODRIVER=dummy "$OUT/snake_gui"
fi
if [ -x "$OUT/maze3d_gui" ]; then
    record maze3d_gui MAZE3D_GUI \
        env RAYLIB_PROOF=1 "$OUT/maze3d_gui"
fi

# Normalise screenshots to PNG next to the raw BMP/PNG the apps write.
for image in calculator_gui snake_gui maze3d_gui text_proof image_proof; do
    if [ -f "$OUT/$image.bmp" ] && command -v sips >/dev/null 2>&1; then
        sips -s format png "$OUT/$image.bmp" --out "$OUT/$image.png" >/dev/null 2>&1 || true
    fi
done

echo "" | tee -a "$PROOF"
echo "PROOF_SUMMARY pass=$pass fail=$fail" | tee -a "$PROOF"
[ "$fail" -eq 0 ]
