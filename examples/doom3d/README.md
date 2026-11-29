# Doom3D - first-person maze shooter in modern C+

A real, playable FPS built in modern C+ (`examples/raylib_demos/doom3d.cp`)
against the vendored raylib 6.2 C ABI. Rendering is GPU-only: `BeginMode3D`,
`DrawCube` walls, textured `GenMeshPlane` floor/ceiling, `DrawSphere` enemies
and a 2D `DrawText` HUD. Textures are generated in code - no art assets.

## PLAY (default)

```sh
sh examples/doom3d/run.sh
```

No environment variable is needed. The runner builds the game on first use (or
whenever the source changes) and then opens a real 800x600 window that stays
alive until you press Esc or close the window.

| Input | Action |
| --- | --- |
| `W` / `S` | move forward / backward, with wall collision |
| `A` / `D` | strafe left / right |
| `Left` / `Right` arrows | turn left / right |
| `Up` / `Down` arrows | look up / down |
| hold right mouse button + move mouse | mouse look |
| left mouse button or `F` | fire; raycast hits reduce enemy health |
| `Esc` | quit (or just close the window) |

The HUD shows `HP`, `AMMO` and `KILLS`. Enemies turn orange/red as they take
damage and disappear at zero health. Shots are traced with
`GetScreenToWorldRay` / `GetRayCollisionSphere`.

## PROOF (deterministic gate)

```sh
DOOM3D_PROOF=1 sh examples/doom3d/run.sh
# DOOM3D_PNG 24592 46af32cdde2e0eacda72df9df9bece921480493696bb9c722747769db28028bd
# DOOM3D 10 10 0
```

Setting `DOOM3D_PROOF=1` (or passing `proof` as the first argument) ignores
live input and runs a fixed five-frame script: one aimed shot at a known enemy,
then a fixed hero view. The game writes a real 800x600 GPU framebuffer capture
to `out/doom3d.png`, stores `crc32 bytes` in `out/doom3d.checksum` and prints:

```
DOOM3D_PROOF crc32=505f9890 bytes=24592 kills=1 frames=5
```

The runner repeats the proof and byte-compares both the PNG and its checksum,
then prints `DOOM3D 10 10 0`. The old entry point
`sh examples/raylib_demos/run_doom.sh` forwards here and behaves identically.

## Files

| path | role |
| --- | --- |
| `examples/raylib_demos/doom3d.cp` | game source (C+ classes `Assets` and `Game`) |
| `examples/doom3d/run.sh` | canonical PLAY / PROOF runner |
| `examples/raylib_demos/run_doom.sh` | compatibility forwarder |
| `examples/doom3d/out/` | generated binary, PNG and checksum (untracked) |

Both modes use the C+ compiler only; the vendored raylib C library is linked
through the compiler's pass-through flags, with no raylib source recompiled.
