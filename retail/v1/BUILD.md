# Firmware build

[中文](BUILD.zh-cn.md)

## Tools

Run `make tools` to install both toolchains from [mwccarm.zip](https://decomp.aetias.com/files/mwccarm.zip).
The first build installs missing tools automatically. The installer checks SHA-256 hashes and keeps matching files.
For offline installation, run the following command.

```sh
python3 tools/get_mwccarm.py --archive path/to/mwccarm.zip
```

`tools/mwccarm/1.2/` preserves the archive directory names. International V1 and V2 use `b56`.
Other revisions default to `base` (MWCC b72), with b56 exceptions for UI, font and audio files
listed in [Makefile](Makefile). Both packages contain identical assemblers, linkers and DLLs.

`make tools` builds the asset converters, symbol exporter and CRC checker in each tool’s own directory under `tools/` with the host C compiler.
The packer is included as `tools/dsfwtool/dsfwtool.exe`. The compiler installation is ignored by Git.

`make clean-tools` runs each host tool’s clean target. `make clean` also removes `build/`, images and symbol files. Both preserve the compilers, packer and reference checksums.

## Revisions and assets

Each `versions/<revision>/config.mk` defines the firmware macro, capacity and checksum end offset. Its sibling `arm7.lcf` and `arm9.lcf` order the memory sections, while `layout.ld` sets the Flash offsets.

Graphics are grouped by use under `graphics/`. Local `rules.mk` files specify conversion parameters. The host compiler uses `-MM -MG` to discover asset dependencies for the selected revision. MWCC compiles target code. Sample IDs follow the line order of `sounds/waves.order`. Message sources live in `strings/messages/`, with both character maps at the project root.

Targets such as `make compare_v3` and `make compare_ique_v1` build and check a single revision with its fixed layout. `make compare_all` checks all ten.

## Components and images

The following steps run automatically for `make v3`.

1. `make graphics` converts BMPs, palettes and tilemaps. `make sounds` assembles 12 WAV samples into a SWAR in fixed ID order. Full builds handle these dependencies automatically.
2. MWCC and MWASM compile the sources. After [MWCC preprocessing](Makefile), `textenc` encodes marked literals using the two character maps. MWLD reads object paths from response files and uses a separate linker script for each CPU. ARM9 emits H, P1, P3 and P5. ARM7 emits P2 and P4. iQue and Korean images also contain a signature region.
3. `dsfwtool` packs the components according to `versions/v3/layout.ld`. Both link maps remain in `build/v3/`. The combined symbol file shares the image basename.
4. Make checks image capacity and symbol output, then computes the CRC32 through the end of the packed data with the calibration region filled with FF in memory. It reads the reference value from `official_v3.crc32`.

## Custom builds

`make v3 LAYOUT=auto` uses [layout_auto.ld](layout_auto.ld) and writes `custom_v3.bin` and `custom_v3.sym`.
P1 starts at `0x200` for international firmware or `0x280` for iQue and Korean firmware.
Both layouts share the same compiled components, image capacity and symbol checks.
With the fixed layout, CRC32 differences produce a warning even for `make compare_all`. The image is kept and the build continues. Components that exceed their allotted space cause packing to fail.
Automatic placement changes Flash offsets only. RAM limits and hardware compatibility still apply.
