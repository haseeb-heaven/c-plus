#!/usr/bin/env python3
"""Generate website/demos/demos.js from the examples/ tree.

The manifest is the single source of truth for the click-to-play gallery:
every entry names its source file, its exact local run command, and whether
it runs in the browser playground (through the WASM toolchain) or only
locally (graphics, windows, shims, filesystem).

Run from the repository root:  python3 website/demos/generate_demos.py
"""
from __future__ import annotations

import json
import re
import shutil
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
DEMOS_DIR = Path(__file__).resolve().parent
SHOTS_DIR = DEMOS_DIR / "shots"
OUT = DEMOS_DIR / "demos.js"
REPO_URL = "https://github.com/haseeb-heaven/c-plus/blob/develop/"

# Playground ids and the example source each one is copied from.  The gallery
# links to the playground with ?example=<id>; the website tests verify that the
# playground example still contains the file bytes.
BROWSER_EXAMPLES = {
    "hello": "examples/cplus_stl/string.cp",
    "array": "examples/cplus_stl/array.cp",
    "stack": "examples/cplus_stl/stack.cp",
    "queue": "examples/cplus_stl/queue.cp",
    "set": "examples/cplus_stl/set.cp",
    "map": "examples/cplus_stl/map.cp",
    "deque": "examples/cplus_stl/deque.cp",
    "list": "examples/cplus_stl/list.cp",
    "forward-list": "examples/cplus_stl/forward_list.cp",
    "priority-queue": "examples/cplus_stl/priority_queue.cp",
    "unordered-map": "examples/cplus_stl/unordered_map.cp",
    "unordered-set": "examples/cplus_stl/unordered_set.cp",
    "flat-map-set": "examples/cplus_stl/flat_map_flat_set.cp",
    "tic-tac-toe-cli": "examples/apps/games/tic_tac_toe_cli.cp",
    "stdlib-001-print-scan": "examples/stdlibs/example_001_print_scan.cp",
    "stdlib-002-arrays": "examples/stdlibs/example_002_arrays.cp",
    "stdlib-003-vectors": "examples/stdlibs/example_003_vectors.cp",
    "stdlib-004-strings": "examples/stdlibs/example_004_strings.cp",
    "stdlib-005-deque-list": "examples/stdlibs/example_005_deque_list.cp",
    "stdlib-006-stack-queue": "examples/stdlibs/example_006_stack_queue.cp",
    "stdlib-007-maps-sets": "examples/stdlibs/example_007_maps_sets.cp",
    "stdlib-008-try-catch": "examples/stdlibs/example_008_try_catch.cp",
    "stdlib-009-raii-scope": "examples/stdlibs/example_009_raii_scope.cp",
    "stdlib-010-text-io-files": "examples/stdlibs/example_010_text_io_files.cp",
    "stdlib-011-language-tour": "examples/stdlibs/example_011_language_tour.cp",
    "safelib-001-alloc-s": "examples/safelibs/example_001_alloc_s.cp",
    "safelib-002-memory-s": "examples/safelibs/example_002_memory_s.cp",
    "safelib-003-string-s": "examples/safelibs/example_003_string_s.cp",
    "safelib-004-format-s": "examples/safelibs/example_004_format_s.cp",
    "safelib-006-safe-c-dropin": "examples/safelibs/example_006_safe_c_dropin.cp",
}

# Curated showcase entries: games, Olive, apps and real-library graphics demos.
# These need a window, an SDK or shim objects, so they run locally only.
SHOWCASE = [
    {
        "id": "pacman",
        "name": "Pac-Man",
        "category": "Games",
        "summary": "Single-file Pac-Man clone ported to Modern C+ on sokol (2D arcade game).",
        "source": "examples/games/pacman/pacman.cp",
        "run": "sh examples/games/run.sh pacman",
        "prove": "sh examples/games/verify.sh",
        "screenshot": "examples/games/screenshots/pacman.png",
        "reason": "Needs a windowed sokol/OpenGL context; the WASM sandbox is terminal-only.",
    },
    {
        "id": "retro-maze-3d",
        "name": "Retro Maze 3D",
        "category": "Games",
        "summary": "First-person 3D maze game from raylib-games, built in Modern C+ (raylib).",
        "source": "examples/games/retro_maze_3d/retro_maze_3d.cp",
        "run": "sh examples/games/run.sh retro_maze_3d",
        "prove": "sh examples/games/verify.sh",
        "screenshot": "examples/games/retro_maze_3d/screenshots/retro_maze_3d.png",
        "reason": "Needs raylib and an OpenGL window; the WASM sandbox is terminal-only.",
    },
    {
        "id": "tic-tac-toe-cli",
        "name": "Tic-Tac-Toe (CLI game)",
        "category": "Games",
        "summary": "Terminal tic-tac-toe against a deterministic opponent, in C+ classes.",
        "source": "examples/apps/games/tic_tac_toe_cli.cp",
        "playground": "tic-tac-toe-cli",
        "run": "printf '5\\n1\\n9\\nq\\n' | ./build/c+ build examples/apps/games/tic_tac_toe_cli.cp --default -I. -o /tmp/ttt && /tmp/ttt",
    },
    {
        "id": "olive-sdl",
        "name": "Olive 2D + SDL3",
        "category": "Olive 2D",
        "summary": "Interactive olive.c software renderer in an SDL3 window (mouse/keyboard controls).",
        "source": "examples/modern_c_ports/olive_demo/olive_sdl_demo.cp",
        "run": "sh examples/modern_c_ports/olive_demo/run_sdl.sh",
        "prove": "sh examples/modern_c_ports/olive_demo/run_sdl.sh",
        "screenshot": "examples/modern_c_ports/olive_demo/screenshots/olive_sdl_view.png",
        "reason": "Needs SDL3 and a window for the interactive demo; run_sdl.sh verifies it headlessly.",
    },
    {
        "id": "olive-still",
        "name": "Olive 2D still frame",
        "category": "Olive 2D",
        "summary": "Deterministic 320x240 olive.c frame written as a PPM (software rasteriser).",
        "source": "examples/modern_c_ports/olive_demo/triangle_demo.cp",
        "run": "sh examples/modern_c_ports/olive_demo/run.sh",
        "prove": "sh examples/modern_c_ports/olive_demo/run.sh",
        "screenshot": "examples/modern_c_ports/olive_demo/screenshots/frame.png",
        "reason": "Writes a PPM to disk; the WASM sandbox has no writable filesystem.",
    },
    {
        "id": "olive-lines",
        "name": "Olive lines and shapes",
        "category": "Olive 2D",
        "summary": "Olive lines, rectangles and circles rendered to a deterministic PPM frame.",
        "source": "examples/modern_c_ports/olive_demo/examples/lines_demo.cp",
        "run": "sh examples/modern_c_ports/olive_demo/run_examples.sh",
        "prove": "sh examples/modern_c_ports/olive_demo/run_examples.sh",
        "screenshot": "examples/modern_c_ports/olive_demo/screenshots/lines.png",
        "reason": "Writes a PPM to disk; the WASM sandbox has no writable filesystem.",
    },
    {
        "id": "olive-text",
        "name": "Olive bitmap font",
        "category": "Olive 2D",
        "summary": "Olive built-in bitmap font rendering to a deterministic PPM frame.",
        "source": "examples/modern_c_ports/olive_demo/examples/text_demo.cp",
        "run": "sh examples/modern_c_ports/olive_demo/run_examples.sh",
        "prove": "sh examples/modern_c_ports/olive_demo/run_examples.sh",
        "screenshot": "examples/modern_c_ports/olive_demo/screenshots/text.png",
        "reason": "Writes a PPM to disk; the WASM sandbox has no writable filesystem.",
    },
    {
        "id": "olive-squish",
        "name": "Olive gradient squish",
        "category": "Olive 2D",
        "summary": "Nested gradient triangles and circles with the olive.c software renderer.",
        "source": "examples/modern_c_ports/olive_demo/examples/squish_demo.cp",
        "run": "sh examples/modern_c_ports/olive_demo/run_examples.sh",
        "prove": "sh examples/modern_c_ports/olive_demo/run_examples.sh",
        "screenshot": "examples/modern_c_ports/olive_demo/screenshots/squish.png",
        "reason": "Writes a PPM to disk; the WASM sandbox has no writable filesystem.",
    },
    {
        "id": "calculator-cli",
        "name": "Calculator (CLI)",
        "category": "Apps",
        "summary": "Expression calculator with a machine-checked proof mode.",
        "source": "examples/apps/calculator/calculator_cli.cp",
        "run": "sh examples/apps/build.sh calculator_cli && CPLUS_PROOF=1 ./examples/apps/out/calculator_cli",
        "prove": "sh examples/apps/run.sh",
        "reason": "Builds against the repository standard library; run locally with the apps bundle.",
    },
    {
        "id": "calculator-tui",
        "name": "Calculator (TUI)",
        "category": "Apps",
        "summary": "ANSI terminal calculator with keyboard-driven expression entry.",
        "source": "examples/apps/calculator/calculator_tui.cp",
        "run": "sh examples/apps/build.sh calculator_tui && CPLUS_PROOF=1 ./examples/apps/out/calculator_tui",
        "prove": "sh examples/apps/run.sh",
        "reason": "Uses the terminal directly; built locally with the apps bundle.",
    },
    {
        "id": "calculator-gui",
        "name": "Calculator (Nuklear GUI)",
        "category": "Apps",
        "summary": "Nuklear immediate-mode GUI calculator linked through the C ABI.",
        "source": "examples/apps/calculator/calculator_gui.cp",
        "run": "sh examples/apps/build.sh calculator_gui && ./examples/apps/out/calculator_gui",
        "prove": "sh examples/apps/run.sh",
        "screenshot": "examples/apps/out/calculator_gui.png",
        "reason": "Needs SDL3 and a window; the WASM sandbox is terminal-only.",
    },
    {
        "id": "snake-gui",
        "name": "Snake (SDL3)",
        "category": "Apps",
        "summary": "2D snake game on SDL3 with audio and a deterministic proof mode.",
        "source": "examples/apps/games/snake_gui.cp",
        "run": "sh examples/apps/build.sh snake_gui && ./examples/apps/out/snake_gui",
        "prove": "sh examples/apps/run.sh",
        "screenshot": "examples/apps/out/snake_gui.png",
        "reason": "Needs SDL3 and a window; the WASM sandbox is terminal-only.",
    },
    {
        "id": "maze3d-gui",
        "name": "Maze 3D (raylib)",
        "category": "Apps",
        "summary": "First-person 3D maze on raylib with a deterministic walk proof.",
        "source": "examples/apps/games/maze3d_gui.cp",
        "run": "sh examples/apps/build.sh maze3d_gui && ./examples/apps/out/maze3d_gui",
        "prove": "sh examples/apps/run.sh",
        "screenshot": "examples/apps/out/maze3d_gui.png",
        "reason": "Needs raylib and a window; the WASM sandbox is terminal-only.",
    },
    {
        "id": "image-proof",
        "name": "Image pipeline (stb_image)",
        "category": "Apps",
        "summary": "Encodes and round-trips a 64x64 PNG with stb_image / stb_image_write.",
        "source": "examples/apps/media/image_proof.cp",
        "run": "sh examples/apps/build.sh image_proof && ./examples/apps/out/image_proof",
        "prove": "sh examples/apps/run.sh",
        "screenshot": "examples/apps/out/image_proof.png",
        "reason": "Writes PNG files on disk; run locally with the stb implementation object.",
    },
    {
        "id": "text-proof",
        "name": "Text rasteriser (stb_truetype)",
        "category": "Apps",
        "summary": "Rasterises a TrueType font and writes a PNG proof image.",
        "source": "examples/apps/media/text_proof.cp",
        "run": "sh examples/apps/build.sh text_proof && ./examples/apps/out/text_proof",
        "prove": "sh examples/apps/run.sh",
        "screenshot": "examples/apps/out/text_proof.png",
        "reason": "Writes PNG files and reads a system font; run locally.",
    },
    {
        "id": "audio-proof",
        "name": "Audio decode (miniaudio)",
        "category": "Apps",
        "summary": "Synthesises a tone, encodes WAV and decodes it back with miniaudio.",
        "source": "examples/apps/media/audio_proof.cp",
        "run": "sh examples/apps/build.sh audio_proof && ./examples/apps/out/audio_proof",
        "prove": "sh examples/apps/run.sh",
        "reason": "Links the miniaudio implementation object and touches the audio device.",
    },
    {
        "id": "video-proof",
        "name": "Video encode (FFmpeg)",
        "category": "Apps",
        "summary": "Generates a 25-frame H.264 MP4 and decodes it back through FFmpeg.",
        "source": "examples/apps/media/video_proof.cp",
        "run": "sh examples/apps/build.sh video_proof && ./examples/apps/out/video_proof",
        "prove": "sh examples/apps/run.sh",
        "reason": "Needs the FFmpeg development libraries and writes an MP4 file.",
    },
    {
        "id": "nuklear-gui",
        "name": "Nuklear GUI",
        "category": "Graphics demos",
        "summary": "Real Nuklear window on the official SDL3 renderer backend.",
        "source": "examples/nuklear_gui/nuklear_gui.cp",
        "run": "sh examples/nuklear_gui/run.sh",
        "prove": "sh examples/nuklear_gui/run.sh",
        "screenshot": "examples/nuklear_gui/screenshots/nuklear_gui.png",
        "reason": "Needs SDL3 and a window; the WASM sandbox is terminal-only.",
    },
    {
        "id": "microui",
        "name": "microui calculator + notes",
        "category": "Graphics demos",
        "summary": "Two microui apps (calculator and notes) on an SDL3 renderer.",
        "source": "examples/microui/calculator.cp",
        "run": "sh examples/microui/run.sh",
        "prove": "sh examples/microui/run.sh",
        "screenshot": "examples/microui/screenshots/microui.png",
        "reason": "Needs SDL3 and a window; the WASM sandbox is terminal-only.",
    },
    {
        "id": "sokol-triangle",
        "name": "sokol triangle (2D)",
        "category": "Graphics demos",
        "summary": "floooh/sokol sample rendering a textured triangle, proof mode + screenshot.",
        "source": "examples/sokol_demos/triangle.cp",
        "run": "sh examples/sokol_demos/run.sh triangle",
        "prove": "sh examples/sokol_demos/run.sh",
        "screenshot": "examples/sokol_demos/screenshots/sokol_triangle.png",
        "reason": "Needs sokol_app/Metal and a window; the WASM sandbox is terminal-only.",
    },
    {
        "id": "sokol-cube",
        "name": "sokol spinning cube (3D)",
        "category": "Graphics demos",
        "summary": "floooh/sokol 3D spinning cube sample in Modern C+, proof mode + screenshot.",
        "source": "examples/sokol_demos/cube.cp",
        "run": "sh examples/sokol_demos/run.sh cube",
        "prove": "sh examples/sokol_demos/run.sh",
        "screenshot": "examples/sokol_demos/screenshots/sokol_cube.png",
        "reason": "Needs sokol_app/Metal and a window; the WASM sandbox is terminal-only.",
    },
    {
        "id": "stb-text-poster",
        "name": "stb_truetype poster",
        "category": "Graphics demos",
        "summary": "Text poster rendered with stb_truetype and written with stb_image_write.",
        "source": "examples/stb_demos/text_poster.cp",
        "run": "sh examples/stb_demos/run.sh text_poster",
        "prove": "sh examples/stb_demos/run.sh",
        "screenshot": "examples/stb_demos/screenshots/stb_text_poster.png",
        "reason": "Writes PNG files and reads a system font; run locally.",
    },
    {
        "id": "stb-image-lab",
        "name": "stb_image plasma + blur",
        "category": "Graphics demos",
        "summary": "Generates a plasma image and box-blurs it through stb_image.",
        "source": "examples/stb_demos/image_lab.cp",
        "run": "sh examples/stb_demos/run.sh image_lab",
        "prove": "sh examples/stb_demos/run.sh",
        "screenshot": "examples/stb_demos/screenshots/stb_image_plasma.png",
        "reason": "Writes PNG files on disk; run locally with the stb implementation object.",
    },
]

CATEGORY_ORDER = [
    "Games",
    "Olive 2D",
    "Apps",
    "Graphics demos",
    "SafeLibs",
    "C+ STL",
    "Modern C ports",
]

# Categories left out of the public gallery.
EXCLUDED_CATEGORIES = {
    "Standard library",
}

LOCAL_STL_RUN = "sh tests/cplus_stl/run_all.sh"


def first_comment(text: str) -> str:
    match = re.search(r"/\*(.*?)\*/", text, re.DOTALL)
    if not match:
        return ""
    lines = [re.sub(r"^\s*\*?\s?", "", line).strip() for line in match.group(1).splitlines()]
    lines = [line for line in lines if line]
    return " ".join(lines[:2])[:220]


def source_url(rel: str) -> str:
    return REPO_URL + rel


def copy_shot(src: str) -> str | None:
    path = ROOT / src
    target = SHOTS_DIR / path.name
    if not path.exists():
        # Keep the committed copy when an example now ships a different format.
        return "shots/" + target.name if target.exists() else None
    SHOTS_DIR.mkdir(parents=True, exist_ok=True)
    if not target.exists() or target.stat().st_size != path.stat().st_size:
        shutil.copyfile(path, target)
    return "shots/" + target.name


def main() -> int:
    demos: list[dict] = []
    seen_sources: set[str] = set()

    def add(entry: dict) -> None:
        if entry.get("category") in EXCLUDED_CATEGORIES:
            return
        entry["sourceUrl"] = source_url(entry["source"])
        if entry.get("screenshot"):
            shot = copy_shot(entry["screenshot"])
            entry["screenshot"] = shot
        demos.append(entry)
        seen_sources.add(entry["source"])

    for item in SHOWCASE:
        entry = dict(item)
        entry["mode"] = "browser" if entry.get("playground") else "local"
        if entry["mode"] == "local" and "reason" not in entry:
            entry["reason"] = "Requires a desktop runtime; the WASM sandbox is terminal-only."
        add(entry)

    # Everything mapped from the playground runs in-browser.
    for pid, rel in BROWSER_EXAMPLES.items():
        if rel in seen_sources:
            continue
        path = ROOT / rel
        if not path.exists():
            continue
        text = path.read_text(encoding="utf-8", errors="replace")
        if rel.startswith("examples/stdlibs/"):
            category = "Standard library"
        elif rel.startswith("examples/safelibs/"):
            category = "SafeLibs"
        elif rel.startswith("examples/apps/"):
            category = "Games"
        else:
            category = "C+ STL"
        entry = {
            "id": "browser-" + pid,
            "name": pid.replace("-", " ").title(),
            "category": category,
            "summary": first_comment(text) or ("Playground example " + pid),
            "source": rel,
            "playground": pid,
            "mode": "browser",
            "run": "./build/c+ build %s --default --no-werror -I. -o /tmp/%s && /tmp/%s"
                   % (rel, pid, pid),
        }
        add(entry)

    # Complete inventory: any remaining .cp example in examples/.
    for path in sorted((ROOT / "examples").rglob("*.cp")):
        rel = path.relative_to(ROOT).as_posix()
        if rel in seen_sources or "/out/" in rel:
            continue
        text = path.read_text(encoding="utf-8", errors="replace")
        name = path.stem.replace("_", " ").title()
        if rel.startswith("examples/stdlibs/"):
            category = "Standard library"
            run = "./build/c+ build %s --default --no-werror -I. -o /tmp/%s && /tmp/%s" % (rel, path.stem, path.stem)
            reason = "Requires local file I/O (or stdin); run locally."
        elif rel.startswith("examples/safelibs/"):
            category = "SafeLibs"
            run = "./build/c+ build %s --default --no-werror -I. -o /tmp/%s && /tmp/%s" % (rel, path.stem, path.stem)
            reason = "Requires a writable file on disk; the WASM sandbox has no filesystem."
        elif rel.startswith("examples/cplus_stl/"):
            category = "C+ STL"
            run = LOCAL_STL_RUN
            reason = "Uses CTL shim objects or memory policies built by the local test gates."
        elif rel.startswith("examples/stdlib_migration/"):
            category = "Standard library"
            run = "sh tests/stdlib_migration/run_modern_string.sh"
            reason = "Links the hardened libc archive and runs with -DCPLUS_NO_HEAP."
        else:
            category = "Modern C ports"
            run = "./build/c+ build %s --default --no-werror --sanitize=none -Iexamples/modern_c_ports -o /tmp/%s && /tmp/%s" % (rel, path.stem, path.stem)
            reason = "Part of the modern-ports proof pack (shared common.h, local build)."
        add({
            "id": "ex-" + path.stem.replace("_", "-"),
            "name": name,
            "category": category,
            "summary": first_comment(text) or name,
            "source": rel,
            "mode": "local",
            "run": run,
            "reason": reason,
        })

    demos.sort(key=lambda d: (CATEGORY_ORDER.index(d["category"]) if d["category"] in CATEGORY_ORDER else 99, d["name"].lower()))
    payload = json.dumps(demos, indent=2)
    OUT.write_text(
        "/* Generated by website/demos/generate_demos.py - do not edit by hand. */\n"
        "window.CPLUS_DEMOS = " + payload + ";\n",
        encoding="utf-8",
    )
    print("demos: %d (%d in-browser, %d local)" % (
        len(demos),
        sum(1 for d in demos if d["mode"] == "browser"),
        sum(1 for d in demos if d["mode"] == "local"),
    ))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
