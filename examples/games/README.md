# C+ 3D Games

Two playable 3D games as C+ sources:

| folder | game |
|---|---|
| `minecraft/` | **C+ Minecraft** - first-person voxel world (WASD, mouse, jump, break/place) |
| `doom/` | **C+ Doom** - first-person shooter (WASD, mouse, fire, weapons) |

```sh
sh examples/games/run.sh minecraft
sh examples/games/run.sh doom
# bounded run:
sh examples/games/run.sh minecraft --test --frames 30
sh examples/games/run.sh doom --frames 15
```

`doom/data/freedoom1-e1m1.wad` is the level asset the game loads.

The `.cp` sources are the C output of the original Goose sample programs,
kept as C+ translation units so they build with `c+` alone (no `.goose`
files in the tree). `run.sh` links them against the Goose runtime and the
native gfx/audio libraries already produced by a local `goose build`.
