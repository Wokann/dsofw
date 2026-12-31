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
| `make eight` | Build the 512 KiB eight-language image |
| `make eight_256` | Build the 256 KiB eight-language image with reserved settings space |
| `make clean` | Remove build outputs while keeping compilers and reference checksums |

Available targets are `v1` through `v7`, `ique_v1`, `ique_v2`, `kor_v1` and `eight`. If GNU Make is installed as `mingw32-make`, use that name in place of `make`.

## Per-revision configuration

Each revision sets its own defaults in `versions/<revision>/config.mk`.
Hotplug, PassMe, five-level backlight control, RSA patch and failsafe recovery default
to `1`. Set any of them to `0` in that file or override it on the command line
for one build. Both eight-language targets read [the same configuration](versions/eight/config.mk).
They share the Korean ARM7 linker script and have independent feature settings.

| Switch | Feature |
| --- | --- |
| `EXTEND_HOTPLUG` | Slot-1 and Slot-2 hotplug in the menu |
| `EXTEND_PASSME` | Start DS programs from Slot-2 or an MK2, MK3 or DSLink in Slot-1 |
| `EXTEND_BACKLIGHT5` | Five backlight levels on supported hardware |
| `EXTEND_RSAPATCH` | Bypass download digest and staged firmware verification |
| `EXTEND_TVOUT` | USG only. Hold L + Select for two seconds in the main menu to toggle TV output |
| `EXTEND_FAILSAFE` | Dual-slot recovery when holding Start and Select at startup |

With hotplug enabled, the menu keeps valid banners even when their titles are blank. Without a valid banner, it displays the short header title, including a blank title for ordinary cards. **Auto Start** is reserved for flagged cards the old menu could not load that now load successfully from the cached prefix and have neither a banner nor a short title. With PassMe also enabled, repeated blank header replies trigger an accessory check. Two consecutive MK2, MK3 or DSLink signature matches show **Legacy Slot-1**. Tap the tile or select it and press **A** to launch. Only then does the firmware read and verify the legacy program. A failed header read alone never identifies an auto-start card.

With PassMe enabled, you can switch Slot-2 modes from anywhere in the main menu. Press **R** for a dual-mode card or hold **R** for about two seconds for a regular GBA game. Raw DS images and accessories have no mode switch.

In DS mode, Slot-2 checks for a directly mapped DS image just as it does for a DS-only card. A valid banner supplies the original icon and title. A missing or damaged banner falls back to the DS mode label. Each slot has its own banner and icon storage. Dual-mode cards that expose only a boot stub still use their own loader.

Hold **L + Select** in the main menu for 120 frames (about two seconds) to toggle TV output when enabled.

`v6`, `v7`, `ique_v2`, `kor_v1` and both sizes of `eight` include TV-out support by default. Every boot starts with two LCDs. Release either key before holding again to restore dual screens. The shortcut is inactive in games. TV output requires compatible hardware and may turn the built-in upper screen yellow. Backlight and user settings remain unchanged.

```sh
make v3 EXTEND_HOTPLUG=0
make ique_v2 EXTEND_PASSME=0 EXTEND_BACKLIGHT5=0
make kor_v1 EXTEND_RSAPATCH=0
make eight EXTEND_TVOUT=0 EXTEND_HOTPLUG=0 EXTEND_PASSME=0 EXTEND_BACKLIGHT5=0 EXTEND_FAILSAFE=0
make eight_256 EXTEND_FAILSAFE=0
```

Default builds create `custom_<revision>.bin` and a matching symbol file in the
repository root. The 256 KiB target writes `custom_eight_256.bin` and
`custom_eight_256.sym`. Changing options updates the same output names.

Fixed retail builds with all features off produce `official_<revision>.bin`
and the matching symbol file. They compare the image against its recorded CRC32.
A mismatch prints a warning. Packing fails on a layout overflow.

Object directories under
`build/features/` use four digits for hotplug, PassMe, backlight and RSA patch,
in that order. The 256 KiB eight-language build also separates recovery and
non-recovery bootstrap objects. `compare_all` and individual retail comparison targets disable every optional feature.
With RSA patch enabled, a retail signature comparison reports its result without
failing the build; image bounds and reserved settings remain enforced.
The eight-language revision changes the signed program streams, so its default
RSA patch setting is required for a bootable image.

The 256 KiB eight-language target also needs a C++17 compiler. This target,
international hotplug and PassMe builds and all failsafe builds require
Python with zlib, `arm-none-eabi-gcc`, `arm-none-eabi-objcopy` and
`arm-none-eabi-nm`. Override `ARM_PREFIX` to select another toolchain path.
Personal settings are excluded from the build.
