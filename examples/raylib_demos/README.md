# Real raylib demos in modern C+

Three genuine GUI demos built with the C+ compiler in default (modern C+)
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

`tools/install_deps.sh` installs the platform libraries (LLVM, SDL3, cmake,
ninja, zstd) with Homebrew, apt, pacman or Chocolatey.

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
