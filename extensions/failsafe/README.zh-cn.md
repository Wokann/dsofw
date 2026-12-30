# Failsafe 双槽救砖

本分支在原版固件前增加独立的 ARM7、ARM9 一级引导。原版菜单、语言和卡槽行为保持不变。

## 使用

关机后插好带有恢复程序的卡，按住 **Start + Select** 再开机。单独按其中一个键或仅插入带有 `BOOT` 标记的卡均按原版流程启动。

- **Slot-1** 优先使用冷启动时 BIOS 已检查并准备好首段的卡。选中后若装载失败，一级引导会停下。
- **Slot-2** 请先关机并拔掉 Slot-1 卡。需要兼容 FlashMe V8a 交接方式的卡端程序。ARM7 从 `0x080000C0` 开始执行，ARM9 等待卡端更新 `0x027FFE24` 中的入口。普通 GBA 游戏卡不适用。

一级引导只负责启动卡端程序，不执行刷写。无可用卡或装载出错时可能没有画面，请关机后检查卡带。恢复依赖开头的固件头和一级引导完整，无法保证在任意擦写中断后都能启动。不要通过中断刷写测试恢复功能。

## 构建

先按[原版构建说明](../../INSTALL.zh-cn.md)配置工具。开启救砖时另需带 zlib 的 Python 3，以及 `arm-none-eabi-gcc`、`arm-none-eabi-objcopy`、`arm-none-eabi-nm`。可通过 `ARM_PREFIX` 指定工具链前缀。

直接选择 `v1` 至 `v7`（256 KiB）或 `ique_v1`、`ique_v2`、`kor_v1`（512 KiB）。本分支默认开启双槽救砖（`EXTEND_FAILSAFE=1`）。设为 `0` 可关闭。

| 命令 | 结果 |
| --- | --- |
| `make v6` 或 `make v6 EXTEND_FAILSAFE=1` | 启用双槽救砖的 `custom_v6.bin` 和 `custom_v6.sym` |
| `make v6 EXTEND_FAILSAFE=0` | 原版 `official_v6.bin` 和 `official_v6.sym` |
| `make -j8 ique_v2` | 神游 DS Lite，512 KiB |
| `make -j8 FIRMWARE=kor_v1 all` | 韩版，512 KiB |
| `make compare_all` | 按固定布局校验十个原版，强制关闭双槽救砖 |

构建先生成固定布局的原版，再用它打包救砖镜像。`custom_<版本>.sym` 对应二级原版程序，一级引导的 `stage7.elf`、`stage9.elf` 和最终镜像 `failsafe.bin` 位于 `build/failsafe/<版本>/`。如需逐字节复现压缩结果，请使用相同的 Python 和 zlib 版本。

`custom_<版本>.bin` 和 `custom_<版本>.sym` 也用于指定 `EXTEND_FAILSAFE=0 LAYOUT=auto` 的构建。两种构建会覆盖同名输出。构建不写入个人设置。

## 布局与校验

1. BIOS 按原有格式装载位于首个 4 KiB 内的一级 P1、P2。ARM7 在读取二级数据前检查组合键。触发救砖时仍会读取用户设置，执行路径不依赖二级固件、字体或菜单资源。
2. 正常开机时，ARM7 从 `0x1000` 读取二级压缩流，ARM9 先校验输入，再解压并核对原版 P1、P2 联合 CRC16。通过后双核分别把原程序搬回原地址并跳转。校验失败时停止交接。
3. 二级数据是原版 P1、P2 合并后的 DEFLATE 流，使用固定码表或存储块。长度和校验值随一级引导编译，无需维护第二份固件头。临时区位于 BIOS 卡带预读范围上方。
4. 构建检查原版 CRC32、一级大小、二级边界、解压结果和 RAM 布局。P3、P4、P5 以及末尾的 Wi-Fi 和用户设置区保留原版布局。512 KiB 镜像保留原有签名数据。
