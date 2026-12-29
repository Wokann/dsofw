# `official_v1` component listings

[中文说明](README.zh-cn.md)

This directory builds all ten retail revisions independently. Run GNU Make here with a GCC-compatible C99 host compiler, Python 3 and MSYS2 command-line tools. The first build installs the required Metrowerks tools in `tools/mwccarm/`. See the [build notes](BUILD.md) for offline installation.

`make compare_v3` builds and checks V3. `make compare_all` checks all ten revisions in sequence. `make clean` removes local build outputs and keeps the compiler and checksum files.

Run `make v1` through `make v7`, `make ique_v1`, `make ique_v2` or `make kor_v1` here to select a revision. Multiple targets
can be built together, for example `make v1 v2 v3`. The default is V1.

Run `make tools` for both toolchains and the host utilities, `make graphics` for graphics and fonts, or `make sounds` for the wave archive. Use `FIRMWARE=kor_v1` to select Korean assets.

Each image has a matching symbol file alongside it, such as `official_v2.sym`.
It combines both CPUs' `.xMAP` files from `build/v2/` in address order.
Names that occur at multiple addresses get an address suffix.

V1–V7, iQue V1, iQue V2 and Korean V1 share the same sources. Each revision's ARM9 and ARM7 linker scripts
select the files to compile and specify section order.

Each target's `config.mk` sets `FW_REGION` and only the version macro for that region.
[include/config.h](include/config.h) uses these values to select `NTR` or `USG`.
For example, iQue V1 uses `FW_REGION == IQUE` and `FW_IQUE_VERSION == 1`.

| Region | Version macro | `NTR` (original DS) | `USG` (DS Lite) |
| --- | --- | --- | --- |
| International `INTL` | `FW_INTL_VERSION` | V1–V5 | V6–V7 |
| iQue `IQUE` | `FW_IQUE_VERSION` | V1 | V2 |
| Korean `KOR` | `FW_KOR_VERSION` | — | V1 |

Intermediate files go in a separate directory per revision, such as `build/v6/`.
The default build uses the revision’s fixed layout and checks the image against its read-only CRC32 file. A mismatch warns without discarding the image or stopping subsequent builds.

### Custom builds

After editing the source or assets, run `make v2 LAYOUT=auto` to create `custom_v2.bin` and
`custom_v2.sym`. All ten revisions use the same [automatic layout](layout_auto.ld).
The packer places components after P1 according to their compressed sizes and skips the retail CRC check.
Run `make v2` to use the fixed layout again.

[ARM9](versions/v1/arm9.lcf) and [ARM7](versions/v1/arm7.lcf) order the C and assembly sections in each
component. [`versions/v1/layout.ld`](versions/v1/layout.ld) defines their offsets in Flash.

| Component | Runtime address | Raw component size |
| --- | --- | --- |
| H | Header | `0x180` |
| P1 | `0x02320000` | `0x111C4` |
| P2 | `0x037FA800` | `0x89A0` |
| P3 | `0x023591A0` | `0x1AB60` |
| P4 | `0x02300200` | `0x106AC` |
| P5 | `0x0239F0E0` | `0x3A7A0` |
