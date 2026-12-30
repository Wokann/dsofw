# extend/backlight5

沿用原分支的硬件判断。支持调光的 CPU-20 主板在四档亮度之间额外提供临时关灯，重新开机使用一级亮度。DS Lite 保持四档，只支持开关的电源芯片仍使用开关。选择不同固件版本不会增加硬件支持的亮度档数。

## 编译

按[原版构建说明](../../INSTALL.zh-cn.md)准备工具。

直接选择 `v1` 至 `v7`（256 KiB）或 `ique_v1`、`ique_v2`、`kor_v1`（512 KiB）。本分支默认开启五级背光（`EXTEND_BACKLIGHT5=1`）。设为 `0` 可关闭。

| 命令 | 结果 |
| --- | --- |
| `make v6` 或 `make v6 EXTEND_BACKLIGHT5=1` | 启用五级背光的 `custom_v6.bin` 和 `custom_v6.sym` |
| `make v6 EXTEND_BACKLIGHT5=0` | 原版 `official_v6.bin` 和 `official_v6.sym` |
| `make -j8 ique_v2` | 神游 DS Lite，512 KiB |
| `make -j8 FIRMWARE=kor_v1 all` | 韩版，512 KiB |
| `make compare_all` | 按固定布局校验十个原版，强制关闭五级背光 |

开启功能时沿用所选版本的编译器和语言资源，按扩展布局链接。中间文件位于 `build/backlight5/<版本>/`，与原版的 `build/<版本>/` 分开。

`custom_<版本>.bin` 和 `custom_<版本>.sym` 也用于指定 `EXTEND_BACKLIGHT5=0 LAYOUT=auto` 的构建。两种构建会覆盖同名输出。构建不写入个人设置。

## 布局

国际版使用工具内置的压缩选项，仍由 BIOS 直接装载 P1 和 P2。

神游和韩版由原版启动代码的复制表搬移新增代码。ARM9 和 ARM7 分别使用 `0x023E0000` 和 `0x03809000` 起始的独立空间。原版 P3、P4 依赖的函数入口和数据地址保持固定，`abi9.s`、`abi7.s` 中的预留尺寸来自对应原版的链接映射。变更布局时应同时复核这些接口、复制表及堆边界。

构建时检查双核装载和清零范围、解压工作区、资源边界、固件容量及设置区。对神游和韩版还要比对签名块及两段实际暂存的压缩流。各版本的原有校验保留。
