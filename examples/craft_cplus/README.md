# Modern C+ voxel sandbox (real gameplay port)

This directory is a **modern C+ reimplementation** of the gameplay of the
classic pure-C voxel sandbox published at <https://github.com/fogleman/craft>
by Michael Fogleman (commit d6888a6e, MIT licensed). The original MIT
notice is preserved verbatim in LICENSE. No original source file is copied:
the renderer uses the vendored raylib 6.2 C ABI in examples/raylib/, and all
engine code here is written in C+ (.cp / .hp) with checked allocations,
scope-owned scratch storage and RAII drop() methods.

## What is actually implemented

- **Voxel world** - 32x32 chunk columns with 96 blocks of height, generated
  from deterministic value-noise fBm (terrain, sand shorelines, grass, flowers,
  trees and clouds). Block properties (transparent / obstacle / plant /
  destructable) mirror the original game.
- **Chunk meshing** - exposed-face culling against the nine-chunk neighbour
  hood, ambient occlusion from corner/side neighbours, column-based skylight,
  crossed quad geometry for plants, and real GPU uploads via raylib
  UploadMesh / DrawMesh. Re-meshing only touches dirty chunks.
- **Ray casting** - 32 sub-steps per block along the sight vector; selects
  either the hit block (break) or the preceding empty block (place), exactly
  like the original previous flag.
- **Block place / break** - left click removes a destructable block (and any
  plant on top), right click places the selected block if it does not intersect
  the player. E/R cycle the item palette.
- **First person movement** - sight/motion vectors, WASD strafing, jump and
  gravity, fly mode, 0.25-unit AABB collision against obstacles, sub-stepped
  integration and respawn on the highest solid block.
- **Input parity with the upstream game** - pointer-lock mouse look
  (raylib `DisableCursor` + `GetMouseDelta`, the equivalent of
  `GLFW_CURSOR_DISABLED`), arrow keys as a mouse-look fallback, Enter as a
  click equivalent, digits 1-9 for direct block selection alongside E/R cycle,
  Tab walk/fly, Shift FOV zoom and F perspective/orthographic toggle. Escape
  releases the pointer; clicking re-locks it.

## C+ safety structure

- ScratchStack is a datastack-style bump allocator: mark() / reset() provide
  nested scratch scopes during meshing and drop() returns the one backing
  allocation when the scope exits.
- VoxWorld and ScratchStack are classes with drop() destructors; chunk byte
  arrays, mesh buffers and scratch memory are all obtained through
  cplus_alloc_array and released exactly once. No raw malloc/free and no
  manual pointer arithmetic.
- VoxPlayer owns only plain state; array traversal uses bounded indices and
  the C+ compiler checked indexing / conversion instrumentation.

## Sources

| file | role |
| --- | --- |
| voxel.hp | block ids, shared structs, class definitions (RAII) |
| voxel_noise.cp | deterministic value noise / fBm |
| voxel_world.cp | terrain generation, chunk storage, meshing, lighting |
| voxel_gameplay.cp | movement, collision, ray casting, place/break |
| voxel_main.cp | raylib window, proof mode, HUD, PNG + checksum |

## Play

Build and launch the real first-person game from the repository root (raylib
6.2 must be vendored in examples/raylib/lib):

    sh examples/craft_cplus/run.sh

With no flags or environment variables this opens a window with pointer lock
and keeps rendering until Esc or the window close button is pressed. Full
controls are live: mouse / arrows look, WASD move, Space jump / fly up,
LMB or Enter break, RMB place, 1-9 and E/R select, Tab walk/fly, Shift zoom
and F perspective/orthographic.

## Deterministic proof

For the reproducible test proof, pass `--proof` (the binary itself also still
honours `RAYLIB_PROOF=1` directly):

    sh examples/craft_cplus/run.sh --proof
    # CRAFT_PNG <bytes> <sha256>
    # CRAFT_CPLUS 10 10 0

The proof runs four fixed frames with a fixed camera path, performs a
deterministic break/place pair, writes a real framebuffer capture to
out/craft.png and an FNV-1a checksum of the world and player state to
out/craft.hash. It also prints a single CRAFT_PROOF line. The runner prints
CRAFT_PNG <bytes> <sha256> with the real screenshot size and digest, then the
CRAFT_CPLUS <cases> <pass> <fail> gate line.
