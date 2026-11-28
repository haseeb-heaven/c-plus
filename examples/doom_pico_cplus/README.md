# C+ raycast FPS (E1M1)

A modern, memory-safe C+ port of a real-time first-person raycasting game.
This is **not** a text/ASCII toy: a DDA wall caster and depth-tested sprite
renderer fill a genuine RGBA framebuffer, which is uploaded to the GPU and
presented with the vendored raylib. HUD, crosshair and a live tile-map
minimap are drawn with raylib's 2D API.

## Provenance

The gameplay, packed tile map, 1-bit art sheets and tuning constants are
ported from the MIT-licensed project **Gualor/doom-pico**
(<https://github.com/Gualor/doom-pico>), copyright (c) 2023 Lorenzo
Gualniera. The original license is preserved verbatim in `LICENSE`.
All logic here has been rewritten in C+ with classes, `drop()` RAII,
managed arrays and datastack scratch; no upstream C source is compiled.

## What is preserved

- DDA grid raycasting with perpendicular-distance correction and side shading.
- Depth-buffered, scaled 1-bit sprites (imps, fireballs, medkits, ammo).
- Enemy states (stand / alert / firing / hit / melee / dead), fireballs,
  melee, shotgun, wall and actor collision, pickups and key-door secrets.
- E1M1 campaign tile map, HUD (health / ammo / kills) and a minimap.

## Building and verifying

From the repository root, with a C+ compiler and the vendored raylib:

    sh examples/raylib_demos/run_doom_pico.sh

The runner prints `DOOM_PICO_CPLUS <cases> <pass> <fail>`.
Set `RAYLIB_PROOF=1` (and optionally `DOOM_PICO_PNG=path`) to run the
deterministic proof: a fixed input script, a real PNG screenshot and a
CRC-32 of its bytes printed as `DOOM_PICO_PROOF ...`. Two runs must be
byte-identical.
