# C+ 3D Games

Three playable 3D games in **Modern C+** (Safe mode): raylib for Minecraft/Doom, SDL2 for Littlewolf:

| folder | game | controls |
|---|---|---|
| `minecraft/` | **C+ Minecraft** | WASD, mouse look, Space jump, LMB break, RMB place, 1/2/3 block |
| `doom/` | **C+ Doom** | WASD, mouse look, Space/LMB shoot |
| `littlewolf/` | **C+ Littlewolf** (converted from glouw/littlewolf, MIT) | WASD move, H/L turn, Esc quit |

```sh
sh examples/games/run.sh minecraft
sh examples/games/run.sh doom
sh examples/games/run.sh littlewolf
```

Doom and Minecraft use the C+ memory policies:

| game | arena | pool | datastack |
|---|---|---|---|
| minecraft | voxel world | hotbar slots | per-frame raycast scratch |
| doom | level map | enemy slots | per-column ray depths |

Headless checks:

```sh
sh examples/games/run.sh minecraft --proof
sh examples/games/run.sh doom --proof
```
