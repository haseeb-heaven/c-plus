# C+ 3D Games

Two playable 3D games, built from the unmodified Goose sample sources and
the Freedoom asset they use:

| file | origin |
|---|---|
| `30_mini_minecraft.goose` | C+ Minecraft source (Goose sample, unmodified) |
| `31_mini_doom.goose` | C+ Doom source (Goose sample, unmodified) |
| `data/freedoom1-e1m1.wad` | Freedoom E1M1, the WAD C+ Doom loads |

`run.sh` automates the whole chain:

1. `goose -o <game>.c <game>.goose --standalone` — Goose compiles its own source to C.
2. `c+ build <game>.c --legacy-c …` — C+ compiles that C and links the Goose
   runtime plus the native gfx/audio libraries Goose reports.

Nothing is reimplemented or invented.

```sh
sh examples/cplus_3d_games/run.sh doom
sh examples/cplus_3d_games/run.sh minecraft
# bounded/proof runs:
sh examples/cplus_3d_games/run.sh doom --frames 15
sh examples/cplus_3d_games/run.sh minecraft
```

Requirements: `goose` on PATH (or `GOOSE_BIN=/path/to/goose`) and a built
C+ compiler (`CPLUS_BIN`, default `build/c+`). Run `goose build` once if the
Goose runtime object has not been produced yet.
