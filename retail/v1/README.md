# `official_v1` component listings

[中文说明](README.zh-cn.md)

Supported revisions include `v1`, `v2`, `v3`, `v4`, `v5`, `v6`, `v7`, `ique_v1`, `ique_v2`.

Run `make tools` to prepare the toolchain or build directly with `make v1`. Use `make compare_all` to check all supported revisions and `make v1 LAYOUT=auto` for automatic component placement. See the [build notes](BUILD.md).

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
