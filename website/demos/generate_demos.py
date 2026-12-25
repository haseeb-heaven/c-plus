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
SHOWCASE = []

CATEGORY_ORDER = [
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
