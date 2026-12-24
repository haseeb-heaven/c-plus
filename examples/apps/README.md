# C+ example apps

Ten self-contained apps that build with the C+ compiler and run end to end.
Each app prints a machine-readable result line; GUI apps also write a
screenshot.

| App | Kind | C+ libraries exercised | Proof line |
| --- | --- | --- | --- |
| `calculator_cli` | CLI | `stdlib/io.hp`, `stdlib/string.hp` | `CALCULATOR_CLI ... ok=2` |
| `calculator_tui` | TUI (ANSI) | `stdlib/io.hp`, `stdlib/string.hp` | `CALCULATOR_TUI ... ok=2` |
| `calculator_gui` | GUI | `stdlib/gui.hp` (Nuklear), `stdlib/audio.hp`, `stdlib/gfx_sdl3.hp` | `CALCULATOR_GUI ... result=14` |
| `tic_tac_toe_cli` | CLI game | `stdlib/io.hp`, `stdlib/string.hp` | `TIC_TAC_TOE moves=5 winner=1` |
| `snake_gui` | 2D game | `stdlib/gfx_sdl3.hp` (SDL3), `stdlib/input.hp`, `stdlib/audio.hp` | `SNAKE_GUI ... score=4` |
| `maze3d_gui` | 3D game | raylib + `stdlib/io.hp` | `MAZE3D_GUI ... won=1` |
| `image_proof` | media | `stdlib/image.hp` (stb_image) | `IMAGE_PROOF ... mismatches=0` |
| `text_proof` | media | `stdlib/text.hp` (stb_truetype) | `TEXT_PROOF ... ink=3589` |
| `audio_proof` | media | `stdlib/audio.hp` (miniaudio) | `AUDIO_PROOF ... decoded=22050` |
| `video_proof` | media | `stdlib/video.hp` (FFmpeg) | `VIDEO_PROOF ... frames=25` |

## Build

```sh
sh examples/apps/build.sh              # all targets
sh examples/apps/build.sh snake_gui    # one target
```

Everything is compiled with the C+ compiler (`build/c+`). The vendored
stb/miniaudio/Nuklear implementation files are compiled once with `clang`,
exactly as their upstreams document; no library is pasted into a `.hp` header.
SDL3, raylib and FFmpeg are system packages discovered with `pkg-config`; a
missing package makes that target `skip`, never silently pass.

## Run the apps and capture screenshots

```sh
sh examples/apps/run.sh
```

This runs every app in deterministic proof mode, writes
`examples/apps/out/proof.txt`, and normalises the GUI screenshots to PNG:

| Screenshot | What it shows |
| --- | --- |
| `calculator/screenshots/calculator_gui.png` | Nuklear calculator after `2+3*4 = 14` |
| `games/screenshots/snake_gui.png` | SDL3 snake after 150 frames |
| `games/screenshots/maze3d_gui.png` | raylib first-person maze corridor + exit cube |
| `media/screenshots/text_proof.png` | TrueType text rasterised by `stdlib/text.hp` |
| `media/screenshots/image_proof.png` | 64×64 gradient round-tripped through PNG |

GUI apps accept `GUI_PROOF=1 SDL_VIDEODRIVER=dummy` (SDL3) or
`RAYLIB_PROOF=1` (raylib) to run headless and screenshot on exit.

## Layout

```
examples/apps/
  build.sh            # C+ build rules for every target
  run.sh              # deterministic proofs + screenshots
  gui_common.hp       # WAV tone writer, proof mode, input helpers
  calculator/         # engine + CLI + TUI + Nuklear GUI
  games/              # tic-tac-toe CLI, SDL3 snake, raylib maze
  media/              # image, text, audio, video proofs
  out/                # build artefacts and screenshots (git-ignored)
```

## Notes

- `print()`/`println()` substitute `{}` only; formatting such as `{:.2f}` is
  not applied. Use `snprintf` when you need fixed precision.
- `scan()` emits a `[CPLUS-FFI]` provenance warning; the examples build with
  `--no-werror` so the warning stays visible without failing the build.
- `video_proof` falls back to `--legacy-c` on FFmpeg 9 because its union
  type-punning headers trip the C+ lifetime checker. See
  [`FFI.md`](../../FFI.md).
- Licences for every third-party component are listed in `THIRD_PARTY.md`.
