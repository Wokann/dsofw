# `official_v1` 组件清单

[English README](README.md)

本目录支持 `v1`, `v2`, `v3`, `v4`, `v5`, `v6`, `v7`, `ique_v1`, `ique_v2`。

运行 `make tools` 准备工具链，或直接运行 `make v1` 构建固件。`make compare_all` 校验所有已支持版本。使用 `make v1 LAYOUT=auto` 自动排列组件。详见[构建说明](BUILD.zh-cn.md)。

[ARM9](versions/v1/arm9.lcf) 和 [ARM7](versions/v1/arm7.lcf) 指定 C 和汇编代码段在各组件中的排列顺序，
[`versions/v1/layout.ld`](versions/v1/layout.ld) 指定各组件在 Flash 中的物理偏移。

| 组件 | 运行地址 | 原始组件长度 |
| --- | --- | --- |
| H | 固件头 | `0x180` |
| P1 | `0x02320000` | `0x111C4` |
| P2 | `0x037FA800` | `0x89A0` |
| P3 | `0x023591A0` | `0x1AB60` |
| P4 | `0x02300200` | `0x106AC` |
| P5 | `0x0239F0E0` | `0x3A7A0` |
