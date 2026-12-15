# Pac-Man (C+ port)

`pacman.cp` is a Modern C+ (Safe mode) port of
[floooh/pacman.c](https://github.com/floooh/pacman.c) (MIT, Andre Weissflog),
a single-file Pac-Man clone written in C99. The original code lives in one
file, readable from top to bottom.

The port is a drop-in translation unit: no new keywords, no changes to C
struct layouts, and no generated runtime C. It compiles with zero C+
diagnostics under `c+ build pacman.cp --default --sanitize=none -std=c99`.

## Compatibility fixes applied to the C source

- `CPLUS_NULLABLE` macro is defined when the compiler does not provide it,
  and nullable out-parameters are marked with it.
- `CPLUS_NONNULL` does not wrap array declarators (struct fields such as
  `ghost[NUM_GHOSTS]` are skipped by the nonnull site check).
- C+ compound literals `(int2_t){x, y}` are not supported; the
  `int2_t` helper functions assign the fields explicitly.
- Array parameters get declared extents, and the tile fetch bounds-checks
  against `TILE_ROM_BYTES`.
- Division-by-zero in the audio volume computations is guarded (double
  division instead of integer division).
- Shift-based bit extraction is replaced by a `kBitMask[8]` table, with
  the result masked to 4 bits.
- `1 << state.game.num_ghosts_eaten` is replaced by a `kGhostScore[8]`
  table.

## Build and run

```sh
sh examples/games/run.sh pacman
```

The runner compiles `pacman.cp` to an object with the C+ compiler, compiles
the vendored sokol implementation (`sokol.c`) as Objective-C, and links
them with the macOS frameworks (QuartzCore, Cocoa, Metal, OpenGL,
AudioToolbox, Foundation) plus `-lobjc`.

`sokol/` headers and `sokol.c` are vendored next to `pacman.cp` in this
directory (`sokol_app.h`, `sokol_gfx.h`, `sokol_audio.h`, `sokol_log.h`,
`sokol_glue.h`, `sokol_letterbox.h`, `sokol.c`).

## Note

The vendored sokol macOS backend segfaults during window creation on the
current macOS toolchain (Objective-C runtime incompatibility in
`[-_sapp_macos_window initWithContentRect:...]`), so the linked binary
builds but crashes before the game loop starts on this machine.
