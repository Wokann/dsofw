# Installation and building

[中文说明](INSTALL.zh-cn.md)

Use a Windows MSYS2 MinGW environment with GNU Make, GCC and Python 3. Run commands from the `dsofw` repository root.
The first build downloads and verifies the [Metrowerks ARM tools](https://decomp.aetias.com/files/mwccarm.zip).
For offline installation, run `python3 tools/get_mwccarm.py --archive /path/to/mwccarm.zip`.

| Command | Purpose |
| --- | --- |
| `make tools` | Install b56 and b72 and build the host utilities |
| `make` | Build V1 |
| `make v3 ique_v2` | Build one or more selected revisions |
| `make compare_v3` | Build and check V3 using its original layout |
| `make compare_all` | Build and check all ten revisions in sequence |
| `make v3 LAYOUT=auto` | Place components according to their compressed sizes |
| `make clean` | Remove build outputs while keeping compilers and reference checksums |

Available targets are `v1` through `v7`, `ique_v1`, `ique_v2` and `kor_v1`. If GNU Make is installed as `mingw32-make`, use that name in place of `make`.

## DS Lite TV output

`v6`, `v7`, `ique_v2` and `kor_v1` enable `EXTEND_TVOUT` by default. For example, `make v6` produces `custom_v6.bin` and `custom_v6.sym` using `build/tvout/v6/`. Use `make v6 EXTEND_TVOUT=0` or `make compare_v6` for the original firmware. NTR revisions do not support this option.

Each boot starts in normal dual-screen mode. In the main menu, hold **L + Select** for about two seconds (120 frames) to toggle TV output. Release either key before the next hold. The shortcut only runs in the main menu and the choice is not saved. TV output needs compatible hardware. It uses the upper LCD lines for video, so the built-in top screen may look yellow. Backlight settings remain unchanged.

## Original builds

Images and symbol files appear in the repository root. Intermediate files go in `build/<revision>/`.
The default build produces files such as `official_v3.bin` and `official_v3.sym` and checks the image against the matching read-only `.crc32` file.
A CRC32 mismatch prints a warning and keeps the image. Packing fails if a component exceeds its allotted space.

Automatic placement produces files such as `custom_v3.bin` and `custom_v3.sym` and skips the retail CRC32 comparison.
It changes only the component offsets in Flash. Image capacity and runtime memory limits still apply.
