#!/bin/sh
# Validate every source path the example suites run by name before any suite
# builds, so a stale path fails fast with the exact missing file instead of
# surfacing later as a compiler error (or a silent clang fallback).
# Prints: EXAMPLES_SOURCES <checked> <present> <missing>
set -u

HERE=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd) || exit 2
ROOT=$(CDPATH= cd -- "$HERE/../.." && pwd) || exit 2
cd "$ROOT" || exit 2

checked=0
present=0
missing=0

need() {
    checked=$((checked + 1))
    if [ -f "$1" ]; then
        present=$((present + 1))
    else
        missing=$((missing + 1))
        echo "EXAMPLES_SOURCES MISSING $1"
    fi
}

need_dir_cp() {
    checked=$((checked + 1))
    found=no
    for _ in "$1"/*.cp; do
        if [ -f "$_" ]; then found=yes; break; fi
    done
    if [ "$found" = yes ]; then
        present=$((present + 1))
    else
        missing=$((missing + 1))
        echo "EXAMPLES_SOURCES MISSING $1/*.cp"
    fi
}

# Suite entry point scripts.
for s in \
    examples/bounded.sh \
    tests/examples/run_examples.sh \
    tests/examples/run_gui.sh \
    tests/examples/gl_probe.sh \
    tests/stdlib_migration/run_modern_string.sh \
    examples/modern_c_ports/run.sh \
    examples/modern_c_ports/olive_demo/run.sh \
    examples/modern_c_ports/olive_demo/run_examples.sh \
    examples/modern_c_ports/olive_demo/run_sdl.sh \
    tests/cplus_stl/run_all.sh \
    examples/apps/build.sh \
    examples/apps/run.sh \
    examples/stb_demos/run.sh \
    examples/sokol_demos/run.sh \
    examples/microui/run.sh \
    examples/nuklear_gui/run.sh \
    examples/games/verify.sh \
    examples/games/run.sh
do
    need "$s"
done

# Sources named explicitly by the suite scripts.
for f in \
    examples/stdlib_migration/modern_string.cp \
    examples/cplus_stl/memory_allocators_crud.cp \
    examples/modern_c_ports/olive_demo/olive.c \
    examples/modern_c_ports/olive_demo/triangle_demo.cp \
    examples/modern_c_ports/olive_demo/olive_sdl_demo.cp \
    examples/modern_c_ports/olive_demo/examples/lines_demo.cp \
    examples/modern_c_ports/olive_demo/examples/text_demo.cp \
    examples/modern_c_ports/olive_demo/examples/squish_demo.cp \
    examples/apps/gui_common.hp \
    examples/apps/media/image_proof.cp \
    examples/apps/media/text_proof.cp \
    examples/apps/media/audio_proof.cp \
    examples/apps/media/video_proof.cp \
    examples/apps/calculator/calculator_cli.cp \
    examples/apps/calculator/calculator_tui.cp \
    examples/apps/calculator/calculator_gui.cp \
    examples/apps/calculator/calculator_engine.hp \
    examples/apps/games/tic_tac_toe_cli.cp \
    examples/apps/games/snake_gui.cp \
    examples/apps/games/maze3d_gui.cp \
    examples/stb_demos/image_lab.cp \
    examples/stb_demos/text_poster.cp \
    examples/sokol_demos/triangle.cp \
    examples/sokol_demos/cube.cp \
    examples/sokol_demos/sokol/sokol.c \
    examples/microui/microui_app.cp \
    examples/microui/calculator.cp \
    examples/nuklear_gui/nuklear_gui.cp \
    examples/games/retro_maze_3d/retro_maze_3d.cp \
    examples/games/pacman/pacman.cp \
    examples/games/pacman/sokol.c
do
    need "$f"
done

# Sources discovered by directory globs.
need_dir_cp examples/stdlibs
need_dir_cp examples/safelibs
need_dir_cp examples/cplus_stl
need_dir_cp examples/modern_c_ports

# Modern C+ ports diff against expected/<name>.txt for each *.cp.
for src in examples/modern_c_ports/*.cp; do
    [ -f "$src" ] || continue
    name=$(basename "$src" .cp)
    need "examples/modern_c_ports/expected/$name.txt"
done

printf 'EXAMPLES_SOURCES %d %d %d\n' "$checked" "$present" "$missing"
[ "$missing" -eq 0 ]
