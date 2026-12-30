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
| `make v3` | Build V3 with [RSA patch](extensions/rsapatch/README.zh-cn.md) enabled by default and produce `custom_v3.bin` and `custom_v3.sym` |
| `make v3 EXTEND_RSAPATCH=0` | Build retail V3 with its original fixed layout |
| `make v3 EXTEND_RSAPATCH=0 LAYOUT=auto` | Disable RSA patch and place components according to their compressed sizes |
| `make clean` | Remove build outputs while keeping compilers and reference checksums |

Available targets are `v1` through `v7`, `ique_v1`, `ique_v2` and `kor_v1`. If GNU Make is installed as `mingw32-make`, use that name in place of `make`.

`EXTEND_RSAPATCH` defaults to `1`. The `compare_*` targets always disable it.

Images and symbol files appear in the repository root. Retail intermediate files go in `build/<revision>/`; feature builds use `build/rsapatch/<revision>/`.
With the feature disabled, the fixed layout produces files such as `official_v3.bin` and `official_v3.sym` and checks the image against the matching read-only `.crc32` file.
A CRC32 mismatch prints a warning and keeps the image. Packing fails if a component exceeds its allotted space.

Feature builds and automatic placement with the feature disabled produce files such as `custom_v3.bin` and `custom_v3.sym` and skip the retail CRC32 comparison. These builds overwrite each other's output for the same revision.
It changes only the component offsets in Flash. Image capacity and runtime memory limits still apply.
