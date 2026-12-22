# 3Dash DS

Nintendo DS port of delugedrop's 3Dash. Levels are plain C files exported by the level editor, graphics/audio are
the native DS files in `Graphics/` and `Audio/` (they end up unchanged in the ROM's NitroFS).

## Build (pick one)
| You have | Do |
|---|---|
| a GitHub account | push the repo -> **Actions -> Build ROM -> artifact `3Dash-DS`** (`3Dash.nds`) |
| Linux / macOS / WSL | `./build.sh` |
| Docker (Windows, any OS) | `build-docker.bat` / `./build-docker.sh` |
| the tools already | `make -j` (needs `arm-none-eabi-gcc`, `python3`, `python3-pil`) |

The result is `3Dash.nds` (~170 MB because of the audio).

## Add a level
Export from `tools/level-editor.html`, drop the `.c` in `Levels/`, build. Only that file is recompiled. See `BUILD.md`.

## Layout
`source/` game (ARM9/ARM7) - `Levels/` level C files - `Audio/` `Graphics/` NitroFS content - `tools/` ROM packer, level tools, editor
