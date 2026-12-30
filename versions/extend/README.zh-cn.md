# extend/hotplug

本分支只提供卡槽热拔插。默认启用 `EXTEND_HOTPLUG`，默认基底为 `kor_v1`。

支持菜单中的 Slot-1 和 Slot-2 换卡。非韩版冷启动继续使用原版 BIOS 回调，菜单换卡时再使用本地 ARM7 传输代码。韩版复用原有模块。仅在原版具有卡尾分类功能的 v7、ique_v2 和 kor_v1 调用该逻辑。

## 编译

按[原版构建说明](../../INSTALL.zh-cn.md)准备工具，然后按对应机型选择 `BASE`。

| 命令 | 结果 |
| --- | --- |
| `make extend` | 韩版 512 KiB |
| `make -j8 extend BASE=ique_v2` | 神游 DS Lite 512 KiB |
| `make -j8 FIRMWARE=extend BASE=v6 all` | 国际版 v6，256 KiB |
| `make extend BASE=v6 EXTEND_HOTPLUG=0` | 关闭功能并输出所选版本的固定布局原版 |

可选 `v1` 至 `v7`（256 KiB）及 `ique_v1`、`ique_v2`、`kor_v1`（512 KiB）。构建按基底使用相应编译器、语言资源和链接脚本，扩展对象分开保存在 `build/extend/<BASE>/`。当前构建输出为 `custom_extend.bin` 和 `custom_extend.sym`。不自动写入个人配置。

## 布局

国际版额外需要带 zlib 的 Python 3、`arm-none-eabi-gcc`、`arm-none-eabi-nm` 和 `arm-none-eabi-objcopy`。可设置 `ARM_PREFIX` 指定工具链前缀。为保留末尾 0x600 字节设置区，P1、P2 合并压缩，开机由双核校验、解压并还原到原地址。一级代码仅负责解压和交接，不包含救砖功能。符号表对应还原后的程序，一级符号见 `build/extend/<BASE>/compact/stage7.elf` 和 `stage9.elf`。

神游和韩版由原版启动代码的复制表搬移新增代码。ARM9 和 ARM7 分别使用 `0x023E0000` 和 `0x03809000` 起始的独立空间。原版 P3、P4 依赖的函数入口和数据地址保持固定，`abi9.s`、`abi7.s` 中的预留尺寸来自对应原版的链接映射。变更布局时应同时复核这些接口、复制表及堆边界。

构建时检查双核装载和清零范围、解压工作区、资源边界、固件容量及设置区。对神游和韩版还要比对签名块及两段实际暂存的压缩流。各版本的原有校验保留。
