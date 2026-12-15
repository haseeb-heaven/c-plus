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

Controls: `W`/`Up` and `S`/`Down` walk forward/backward; `A`/`Left` and
`D`/`Right` turn; hold the right mouse button and move the mouse to look;
`F` or left mouse button fires; `Space` or left `Shift` jumps (view height);
`Esc` closes the window. The HUD shows health, ammo and kills.

## What is preserved

- DDA grid raycasting with perpendicular-distance correction and side shading.
- Depth-buffered, scaled 1-bit sprites (imps, fireballs, medkits, ammo).
- Enemy states (stand / alert / firing / hit / melee / dead), fireballs,
  melee, shotgun, wall and actor collision, pickups and key-door secrets.
- E1M1 campaign tile map, HUD (health / ammo / kills) and a minimap.

## Play or prove

The canonical runner is `examples/raylib_demos/run_doom_pico.sh`. It builds
with the C+ compiler only and links the vendored raylib.

PLAY - the real E1M1 raycasting FPS (no arguments):

    sh examples/raylib_demos/run_doom_pico.sh

This opens a real windowed game and stays open until Esc or the window is
closed. WASD (or arrow keys) move and turn, Space jumps, F or left-click
fires; the HUD and minimap update live. Under `timeout 3` the game stays
alive and is killed by the timeout (exit 124).

PROOF - the deterministic gate:

    sh examples/raylib_demos/run_doom_pico.sh proof
    sh examples/raylib_demos/run_doom_pico.sh --proof
    # DOOM_PICO_CPLUS 12 12 0

This runs the fixed five-frame script twice, checks the real 640x480 PNG,
its CRC-32 and byte-for-byte repeatability, and prints
`DOOM_PICO_CPLUS <cases> <pass> <fail>`. The source enters this mode only
when `RAYLIB_PROOF` is set; set it (and optionally `DOOM_PICO_PNG=path`)
directly on the binary for the same `DOOM_PICO_PROOF ...` output.
