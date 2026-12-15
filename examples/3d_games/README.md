# C+ 3D games

Playable C+ ports of the Goose 3D game samples, built with raylib.

![mini minecraft](screenshots/mini_minecraft.png)

![mini doom](screenshots/mini_doom.png)

| game | source | controls |
|---|---|---|
| `mini_minecraft.cp` | `samples/30_mini_minecraft.goose` | WASD move, mouse look, Space jump, LMB break, RMB place, 1/2/3 block |
| `mini_doom.cp` | `samples/31_mini_doom.goose` | WASD move/strafe, mouse or arrows look, Space/LMB shoot |

```sh
sh examples/3d_games/run.sh minecraft
sh examples/3d_games/run.sh doom
```

raylib comes from the system install or the bundled `third_party/raylib`
source (see `examples/raylib_demos/raylib_env.sh`).

## Memory policies used

| game | arena | pool | datastack |
|---|---|---|---|
| minecraft | voxel world | hotbar slots | per-frame raycast scratch |
| doom | level map | enemy slots (x, z, hp) | per-column ray depths |

One-page comparison: `examples/cplus_stl/MEMORY_POLICIES.md`.

## Headless checks

```sh
MINECRAFT_PROOF=1 ./examples/3d_games/out/mini_minecraft
DOOM_PROOF=1      ./examples/3d_games/out/mini_doom
```
