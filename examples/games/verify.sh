#!/bin/sh
# Deterministic end-to-end proof for the single-file C+ games.
# Builds each game with the current C+ compiler, runs it in headless proof
# mode (fixed frame count + framebuffer capture) and checks the proof line
# and the captured frame.
# Prints: GAMES_TEST <cases> <pass> <fail>
set -u
DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
. "$DIR/../bounded.sh"

cd "$DIR" || exit 2
export PATH=/usr/bin:/bin:/usr/sbin:/sbin:/opt/homebrew/bin
unset SDKROOT
OUT="$DIR/out"
SHOTS="$DIR/pacman/screenshots"
mkdir -p "$OUT" "$SHOTS" "$DIR/retro_maze_3d/screenshots"

cases=0; pass=0; fail=0
check() { cases=$((cases + 1)); if [ "$1" = ok ]; then pass=$((pass + 1)); else fail=$((fail + 1)); echo "GAMES_TEST FAIL $2"; fi; }

# --- Pac-Man (sokol) --------------------------------------------------------
rm -f "$OUT/pacman.ppm" "$OUT/pacman.proof.log"
if PACMAN_PROOF=1 bounded 180 sh "$DIR/run.sh" pacman >"$OUT/pacman.proof.log" 2>&1; then
    check ok pacman-build-run
else
    check no pacman-build-run; tail -6 "$OUT/pacman.proof.log"
fi
grep -q 'PACMAN_GAME frames=90 gamestate=1 score=' "$OUT/pacman.proof.log" && check ok pacman-marker || check no pacman-marker
[ -s "$OUT/pacman.ppm" ] && check ok pacman-frame || check no pacman-frame
[ "$(head -c 2 "$OUT/pacman.ppm" 2>/dev/null)" = "P6" ] && check ok pacman-frame-magic || check no pacman-frame-magic
if command -v sips >/dev/null 2>&1 && [ -s "$OUT/pacman.ppm" ]; then
    if sips -s format png "$OUT/pacman.ppm" --out "$SHOTS/pacman.png" >/dev/null 2>&1; then
        check ok pacman-png
    else
        check no pacman-png
    fi
fi

# --- Retro Maze 3D (raylib) -------------------------------------------------
rm -f "$DIR/retro_maze_3d/screenshots/retro_maze_3d.png" "$OUT/retro_maze_3d.proof.log"
if RAYLIB_PROOF=1 bounded 180 sh "$DIR/run.sh" retro_maze_3d >"$OUT/retro_maze_3d.proof.log" 2>&1; then
    check ok retro-maze-build-run
else
    check no retro-maze-build-run; tail -6 "$OUT/retro_maze_3d.proof.log"
fi
grep -q 'RETRO_MAZE_3D frames=45 screen=3' "$OUT/retro_maze_3d.proof.log" && check ok retro-maze-marker || check no retro-maze-marker
[ -s "$DIR/retro_maze_3d/screenshots/retro_maze_3d.png" ] && check ok retro-maze-frame || check no retro-maze-frame
[ "$(head -c 4 "$DIR/retro_maze_3d/screenshots/retro_maze_3d.png" 2>/dev/null)" = "$(printf '\211PNG')" ] && check ok retro-maze-frame-magic || check no retro-maze-frame-magic

echo "GAMES_TEST $cases $pass $fail"
[ "$fail" -eq 0 ]
