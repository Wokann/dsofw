# `official_v1` 组件清单

[English README](README.md)

[安装与构建](../../INSTALL.zh-cn.md)

[ARM9](arm9.lcf) 和 [ARM7](arm7.lcf) 指定 C 和汇编代码段在各组件中的排列顺序，
[`versions/v1/layout.ld`](layout.ld) 指定各组件在 Flash 中的物理偏移。

| 组件 | 运行地址 | 原始组件长度 |
| --- | --- | --- |
| H | 固件头 | `0x180` |
| P1 | `0x02320000` | `0x111C4` |
| P2 | `0x037FA800` | `0x89A0` |
| P3 | `0x023591A0` | `0x1AB60` |
| P4 | `0x02300200` | `0x106AC` |
| P5 | `0x0239F0E0` | `0x3A7A0` |
