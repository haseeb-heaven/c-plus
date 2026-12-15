# C+ 3D Games

Two playable 3D games in **Modern C+** (Safe mode), built with raylib:

| folder | game | controls |
|---|---|---|
| `minecraft/` | **C+ Minecraft** | WASD, mouse look, Space jump, LMB break, RMB place, 1/2/3 block |
| `doom/` | **C+ Doom** | WASD, mouse look, Space/LMB shoot |

```sh
sh examples/games/run.sh minecraft
sh examples/games/run.sh doom
```

Both use the C+ memory policies:

| game | arena | pool | datastack |
|---|---|---|---|
| minecraft | voxel world | hotbar slots | per-frame raycast scratch |
| doom | level map | enemy slots | per-column ray depths |

Headless checks:

```sh
sh examples/games/run.sh minecraft --proof
sh examples/games/run.sh doom --proof
```
