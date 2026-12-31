# extend/passme

保持原来的 Slot-2 DS 启动方式。双模式卡可按 R 切换，普通 GBA 卡可长按 R 两秒强制切换。Slot-2 DS 提示使用各原版固件实际链接的消息库。国际版和神游版保留意大利语，神游版使用中文，韩版保持原语言表。

## MK2、MK3 和 DSLink

开机前插好旧卡。若主菜单未识别到标准 Slot-1 卡，长按 **L + Select** 约 45 帧，尝试直接启动卡内菜单。装载后会复读两个处理器的程序和卡头。失败时播放提示音，松开组合键后可重试。此入口不需要 Slot-2 配套卡，也不依赖热拔插功能。

仅在手动触发时使用 FlashMe V7 的旧卡协议。识别或装载失败时留在主菜单。请仅对这三类卡使用该组合键，其他未识别的卡也可能收到探测命令。

## 编译

按[原版构建说明](../../INSTALL.zh-cn.md)准备工具。

直接选择 `v1` 至 `v7`（256 KiB）或 `ique_v1`、`ique_v2`、`kor_v1`（512 KiB）。本分支默认开启PassMe（`EXTEND_PASSME=1`）。设为 `0` 可关闭。

| 命令 | 结果 |
| --- | --- |
| `make v6` 或 `make v6 EXTEND_PASSME=1` | 启用PassMe的 `custom_v6.bin` 和 `custom_v6.sym` |
| `make v6 EXTEND_PASSME=0` | 原版 `official_v6.bin` 和 `official_v6.sym` |
| `make -j8 ique_v2` | 神游 DS Lite，512 KiB |
| `make -j8 FIRMWARE=kor_v1 all` | 韩版，512 KiB |
| `make compare_all` | 按固定布局校验十个原版，强制关闭PassMe |

开启功能时沿用所选版本的编译器和语言资源，按扩展布局链接。中间文件位于 `build/passme/<版本>/`，与原版的 `build/<版本>/` 分开。

`custom_<版本>.bin` 和 `custom_<版本>.sym` 也用于指定 `EXTEND_PASSME=0 LAYOUT=auto` 的构建。两种构建会覆盖同名输出。构建不写入个人设置。

## 布局

国际版额外需要带 zlib 的 Python 3、`arm-none-eabi-gcc`、`arm-none-eabi-nm` 和 `arm-none-eabi-objcopy`。可设置 `ARM_PREFIX` 指定工具链前缀。为保留末尾 0x600 字节设置区，P1、P2 合并压缩，开机由双核校验、解压并还原到原地址。一级代码仅负责解压和交接，不包含救砖功能。符号表对应还原后的程序，一级符号见 `build/passme/<版本>/compact/stage7.elf` 和 `stage9.elf`。

神游和韩版由原版启动代码的复制表搬移新增代码。ARM9 和 ARM7 分别使用 `0x023E0000` 和 `0x03809000` 起始的独立空间。原版 P3、P4 依赖的函数入口和数据地址保持固定，`abi9.s`、`abi7.s` 中的预留尺寸来自对应原版的链接映射。变更布局时应同时复核这些接口、复制表及堆边界。

构建时检查双核装载和清零范围、解压工作区、资源边界、固件容量及设置区。对神游和韩版还要比对签名块及两段实际暂存的压缩流。各版本的原有校验保留。
