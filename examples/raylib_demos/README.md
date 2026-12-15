# Real raylib demos in modern C+

Five genuine GUI demos built with the C+ compiler in default (modern C+)
mode - not `--legacy-c`. Each uses C+ `class` state and methods, compiled
from a `.cp` source. These are real windowed / GPU-rendered applications.

## Screenshots (real framebuffer captures)

![2D shapes GUI](screenshots/shapes2d.png)

![Text GUI](screenshots/text2d.png)

![Real GPU 3D cube](screenshots/cube3d.png)

## Demos

- `shapes2d.cp` - real 2D window: moving box, circles, mouse/keyboard input.
- `text2d.cp` - real text rendering with the built-in raylib font.
- `cube3d.cp` - real GPU 3D: `BeginMode3D`, `DrawCube`, orbital camera, grid.
- `doom3d.cp` - playable FPS: WASD/arrow/mouse look, firing, enemies, HP HUD.
- `minecraft3d.cp` - playable first-person block world: WASD/mouse, place/break blocks.

```sh
sh examples/raylib_demos/run.sh
# RAYLIB_DEMOS 12 12 0
```

## raylib resolution

Raylib is a platform graphics library, not part of the C+ compiler. The
runners use `raylib_env.sh`, which resolves it in this order:

1. `CPLUS_RAYLIB` (explicit prefix)
2. `examples/raylib` (legacy vendored tree)
3. system raylib via `pkg-config` / Homebrew
4. the **bundled source** in `third_party/raylib`, built once into
   `examples/raylib_demos/out/raylib`

So the demos work with either an installed raylib or the source bundled in
this repository. Force the bundled build with:

```sh
CPLUS_RAYLIB_MODE=vendored sh examples/raylib_demos/run.sh
# RAYLIB_DEMOS 12 12 0
```

`tools/install_deps.sh` installs the platform libraries (LLVM, SDL3, raylib,
cmake, ninja, zstd) with Homebrew, apt, pacman or Chocolatey.

## Exact commands (from repository root)

```sh
export PATH=/usr/bin:/bin:/usr/sbin:/sbin:/opt/homebrew/bin:$PATH
unset SDKROOT
C=build/c+   # or build-alpha/c+
. examples/raylib_demos/raylib_env.sh
OUT=examples/raylib_demos/out
mkdir -p "$OUT"
raylib_setup "$PWD" "$OUT"      # sets RL and RAYLIB_LIBS

# Build one demo (modern C+, real .cp):
$C build examples/raylib_demos/shapes2d.cp --default --sanitize=none \
  -I. -I"$RL/include" -o /tmp/shapes2d -- $RAYLIB_LIBS

# Run it:
RAYLIB_PROOF=1 /tmp/shapes2d     # deterministic PNG proof in out/
/tmp/shapes2d                    # real interactive GUI window

# Run all three demos with verification:
sh examples/raylib_demos/run.sh  # RAYLIB_DEMOS 12 12 0
```

`cube3d.cp` uses the same command with the source name changed; it renders
real GPU 3D via `BeginMode3D`/`DrawCube`.

## doom3d.cp - play or prove

`doom3d.cp` is a genuine first-person maze shooter. Its runner is
`examples/raylib_demos/run_doom.sh`.

PLAY - no arguments: opens a real interactive window that stays open until
Esc or window close (WASD move, arrows or hold-RMB look, LMB/F fire,
HP/AMMO/KILLS HUD):

```sh
sh examples/raylib_demos/run_doom.sh
```

PROOF - deterministic five-frame PNG and CRC-32 evidence for the gate:

```sh
sh examples/raylib_demos/run_doom.sh proof
# DOOM3D_PROOF crc32=... kills=1 frames=5
```

`run_doom_pico.sh` runs the source-based Doom Pico port
(`examples/doom_pico_cplus`) with the same play/proof switch:

```sh
sh examples/raylib_demos/run_doom_pico.sh proof   # DOOM_PICO_CPLUS 12 12 0
```

## minecraft3d.cp - play or prove

`minecraft3d.cp` is a genuine first-person block world (WASD move, mouse look,
left/right click to place/break blocks). Its runner is
`examples/raylib_demos/run_minecraft.sh`.

PLAY - no arguments: opens a real interactive window that stays open until Esc
or window close (the runner execs the game directly; no proof variables):

```sh
sh examples/raylib_demos/run_minecraft.sh
```

PROOF - deterministic four-frame PNG and checksum evidence for the gate:

```sh
sh examples/raylib_demos/run_minecraft.sh proof   # or --proof
# MINECRAFT3D 12 12 0
```

Proof mode is enabled only by the `RAYLIB_PROOF` environment variable, which the
runner sets on the `proof` path; the default path uses `while (!WindowShouldClose())`.
