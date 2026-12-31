# extend/hotplug

支持菜单中的 Slot-1 和 Slot-2 换卡。非韩版冷启动继续使用原版 BIOS 回调，菜单换卡时再使用本地 ARM7 传输代码。韩版复用原有模块。仅在原版具有卡尾分类功能的 v7、ique_v2 和 kor_v1 调用该逻辑。

开盖、准备启动及菜单定期复核时，除芯片 ID 外还会比对可读取的横幅或程序片段。子界面使用进入时保存的样本，不覆盖联机下载使用的卡头。无可比样本时只能依据芯片 ID 判断。

慢启动卡带可延后读取横幅，缺少横幅时显示卡头标题。热插入后由玩家选择启动。Slot-2 的设备识别和写入前复核使用冷启动保存的卡头末尾 64 字节，未知扩展卡只显示插入状态。

## 编译

按[原版构建说明](../../INSTALL.zh-cn.md)准备工具。

直接选择 `v1` 至 `v7`（256 KiB）或 `ique_v1`、`ique_v2`、`kor_v1`（512 KiB）。本分支默认开启卡槽热拔插（`EXTEND_HOTPLUG=1`）。设为 `0` 可关闭。

| 命令 | 结果 |
| --- | --- |
| `make v6` 或 `make v6 EXTEND_HOTPLUG=1` | 启用卡槽热拔插的 `custom_v6.bin` 和 `custom_v6.sym` |
| `make v6 EXTEND_HOTPLUG=0` | 原版 `official_v6.bin` 和 `official_v6.sym` |
| `make -j8 ique_v2` | 神游 DS Lite，512 KiB |
| `make -j8 FIRMWARE=kor_v1 all` | 韩版，512 KiB |
| `make compare_all` | 按固定布局校验十个原版，强制关闭卡槽热拔插 |

开启功能时沿用所选版本的编译器和语言资源，按扩展布局链接。中间文件位于 `build/hotplug/<版本>/`，与原版的 `build/<版本>/` 分开。

`custom_<版本>.bin` 和 `custom_<版本>.sym` 也用于指定 `EXTEND_HOTPLUG=0 LAYOUT=auto` 的构建。两种构建会覆盖同名输出。构建不写入个人设置。

## 布局

国际版额外需要带 zlib 的 Python 3、`arm-none-eabi-gcc`、`arm-none-eabi-nm` 和 `arm-none-eabi-objcopy`。可设置 `ARM_PREFIX` 指定工具链前缀。为保留末尾 0x600 字节设置区，P1、P2 合并压缩，开机由双核校验、解压并还原到原地址。一级代码仅负责解压和交接，不包含救砖功能。符号表对应还原后的程序，一级符号见 `build/hotplug/<版本>/compact/stage7.elf` 和 `stage9.elf`。

神游和韩版由原版启动代码的复制表搬移新增代码。ARM9 和 ARM7 分别使用 `0x023E0000` 和 `0x03809000` 起始的独立空间。原版 P3、P4 依赖的函数入口和数据地址保持固定，`abi9.s`、`abi7.s` 中的预留尺寸来自对应原版的链接映射。变更布局时应同时复核这些接口、复制表及堆边界。

构建时检查双核装载和清零范围、解压工作区、资源边界、固件容量及设置区。对神游和韩版还要比对签名块及两段实际暂存的压缩流。各版本的原有校验保留。
