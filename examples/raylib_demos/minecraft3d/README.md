# Minecraft3D - a real 3D block world in modern C+

`minecraft3d.cp` is a genuine GPU-rendered, Minecraft-style voxel demo built
with the C+ compiler (default modern-C+ mode, **not** `--legacy-c`) against the
vendored **raylib 6.2** C library. No raylib source is rebuilt and no C ABI is
changed: the C+ driver passes `-L`, `-l`, `-Wl,-rpath` and the macOS
frameworks through to the host linker unchanged.

The demo renders a real 3D scene with `BeginMode3D` / `EndMode3D`, a
`Camera3D` perspective orbit camera, `DrawCube` for every solid voxel and
`DrawCubeWires` for exposed block edges, plus a ground grid. A procedural
terrain generator (deterministic unsigned hash) fills a 16 x 8 x 16 grid with
stone, dirt, grass, wood, water and trees. A day/night clock tints both the sky
and the block colours (cold blue at night, full brightness at noon).

## C+ safety model

- `class MinecraftWorld` owns the voxel grid as a fixed, bounds-checked array;
  this is managed world storage with deterministic `drop()` (RAII), invoked on
  scope exit. The `drop()` zeroes all owned state and is idempotent.
- `resource struct FileGuard` owns the proof PNG stream in `png_checksum()`
  and `png_size()`; every return path closes it.
- No `malloc`, no raw heap, no new keywords, no changes to C struct layouts.

## Controls (interactive window)

| Input | Action |
| --- | --- |
| Left click | Break the voxel under the cursor (GPU ray/AABB pick) |
| Right click | Place a wood voxel on the face you clicked |
| Arrow keys | Orbit the camera (yaw / pitch) |
| Middle mouse drag | Orbit the camera |
| W / A / S / D | Pan the orbit target across the world |
| Q / E | Zoom out / zoom in |
| T | Toggle instant day / night lighting |
| R | Regenerate the deterministic terrain |
| Esc | Close the window |

Run from the repository root (the runner builds first):

```sh
sh examples/raylib_demos/run_minecraft.sh        # PLAY: real interactive GUI window
sh examples/raylib_demos/run_minecraft.sh proof  # PROOF gate: MINECRAFT3D 12 12 0
```

## Deterministic proof mode

```sh
RAYLIB_PROOF=1 ./out/minecraft3d
# MINECRAFT3D_PROOF frames=4 blocks=946 edits=2 light=DAY png=screenshots/minecraft3d.png checksum=334cbf12 size=31702
```

In proof mode all input is ignored, the clock is pinned to noon, and a fixed
break + place edit sequence runs. The demo renders four real GPU frames, saves
the third frame to `screenshots/minecraft3d.png` (override with
`MINECRAFT3D_PNG=...`), then prints a line containing:

- `frames` - number of rendered frames (4),
- `blocks` / `edits` - world state after the deterministic edits,
- `light` - `DAY` or `NIGHT`,
- `png` - screenshot path,
- `checksum` - 32-bit FNV-1a hash over the actual PNG bytes,
- `size` - PNG byte length.

Proof mode exits non-zero if the PNG is missing/empty or fewer than four frames
were rendered. Two consecutive proof runs produce byte-identical PNGs.

## Gate (real PNG, real checksum)

```sh
sh examples/raylib_demos/run_minecraft.sh proof
# MINECRAFT3D 12 12 0
```

The 12 checks are: build, first proof run, PNG exists, PNG magic, PNG IHDR =
640x480, PNG size > 1000 bytes, proof line present, `frames=4`, checksum
format, second proof run, byte-identical PNG between runs, non-zero block
count. The gate does not substitute a canned image: the PNG is written by
raylib's `TakeScreenshot` from the live framebuffer.

Evidence captured on macOS/arm64 with the vendored raylib 6.2 dynamic library:

| Artifact | Value |
| --- | --- |
| Screenshot | `screenshots/minecraft3d.png` (640 x 480, 31702 bytes) |
| SHA-256 of PNG | `53001bbbf7cb495e6638894787a9076c3a279418cbeaf7f990851f71ed8c47f8` |
| Printed FNV-1a checksum | `334cbf12` |
| Exact gate output | `MINECRAFT3D 12 12 0` |
