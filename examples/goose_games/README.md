# Exact Goose 3D games, built with C+

The unmodified Goose 3D game samples and the asset Goose's Doom sample uses:

| file | origin |
|---|---|
| `30_mini_minecraft.goose` | `aardappel/goose` samples |
| `31_mini_doom.goose` | `aardappel/goose` samples |
| `data/freedoom1-e1m1.wad` | Freedoom E1M1, the WAD Goose's sample loads |

`run.sh` automates the whole chain:

1. `goose -o <game>.c <game>.goose --standalone` — Goose compiles its own source to C.
2. `c+ build <game>.c --legacy-c …` — C+ compiles that C and links the Goose
   runtime plus the native gfx/audio libraries Goose reports.

Nothing is reimplemented or invented.

```sh
sh examples/goose_games/run.sh doom
sh examples/goose_games/run.sh minecraft
# bounded/proof runs:
sh examples/goose_games/run.sh doom --frames 15
sh examples/goose_games/run.sh minecraft
```

Requirements: `goose` on PATH (or `GOOSE_BIN=/path/to/goose`) and a built
C+ compiler (`CPLUS_BIN`, default `build/c+`). Run `goose build` once if the
Goose runtime object has not been produced yet.
