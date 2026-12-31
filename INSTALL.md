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

Images and symbol files appear in the repository root. Intermediate files go in `build/<revision>/`.
The default build produces files such as `official_v3.bin` and `official_v3.sym` and checks the image against the matching read-only `.crc32` file.
A CRC32 mismatch prints a warning and keeps the image. Packing fails if a component exceeds its allotted space.

Automatic placement produces files such as `custom_v3.bin` and `custom_v3.sym` and skips the retail CRC32 comparison.
It changes only the component offsets in Flash. Image capacity and runtime memory limits still apply.

## Experimental 256 KiB builds

Install a C++17 host compiler and devkitARM with `arm-none-eabi-gcc` and
`arm-none-eabi-objcopy` on PATH. Each target builds independently.

| Command | Image |
| --- | --- |
| `make ique_v1_256` | `custom_ique_v1_256.bin` |
| `make ique_v2_256` | `custom_ique_v2_256.bin` |
| `make kor_v1_256` | `custom_kor_v1_256.bin` |

The matching `.sym` describes the restored components. See `stage9.elf` and
`stage7.elf` in `build/<revision>_256/` for bootstrap symbols. The 512 KiB
`reference.bin` there is an intermediate file for checking the packed streams.

`layout_256.ld` reserves space for the original signature and both bootstraps.
The archive at `0x2000` contains the programs, resources and main font bitmaps.
The packer stores the bitmaps directly when they fit (Korean). Otherwise (iQue),
it predicts each pixel from its neighbors and position and applies lossless range coding.
ARM7 reads the declared archive length over SPI and computes the full CRC
during transfer. ARM9 checks the first 64 KiB separately and begins decoding
the program. It waits for the full CRC before reading beyond this prefix.
ARM9 uses an ITCM stack and shares 16 KiB of DTCM between the decoder model
and match table. Shared output stays uncached and writes drain before handoff.
Once both checks pass, ARM7 restores the P5 bitmaps while ARM9 continues
unpacking. ARM9 writes only
the resources before and after the bitmaps in P5. ARM7 reserves 4 KiB for its
font model and stack. ARM9 reuses about 516 KiB of scratch space to unpack the
archive and restore the retail P3 and P4 streams at `0x02300000`. Both CPUs
finish before the original firmware takes over. The build checks all five
components in both completion orders and compares both streams byte for byte.

Wi-Fi access points start at `0x3FA00` and the user settings copies at `0x3FE00`
and `0x3FF00`. Device calibration and settings are unconfigured. Boot, startup
time and settings writes still need hardware testing.
