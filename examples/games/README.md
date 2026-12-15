# Single-file C games in Modern C+

Real single-file games originally written in C, built with the C+ compiler in
default (modern C+) mode - not `--legacy-c`:

| Game | Origin | Graphics | Type |
| --- | --- | --- | --- |
| `retro_maze_3d/` | [raysan5/raylib-games](https://github.com/raysan5/raylib-games) (zlib) | raylib | 3D first-person maze game |
| `pacman/` | [floooh/pacman.c](https://github.com/floooh/pacman.c) (MIT) | sokol | 2D arcade game |

Run one:

```sh
sh examples/games/run.sh retro_maze_3d
sh examples/games/run.sh pacman
```

Each game directory has its own README, LICENSE and notes on the C+
compatibility fixes applied to the original C source.
