# 安装与构建

[English](INSTALL.md)

在 Windows 的 MSYS2 MinGW 环境中安装 GNU Make、GCC 和 Python 3，以下命令均在 `dsofw` 根目录运行。
首次构建会自动下载并校验 [Metrowerks ARM 工具链](https://decomp.aetias.com/files/mwccarm.zip)。
离线安装可运行 `python3 tools/get_mwccarm.py --archive /path/to/mwccarm.zip`。

| 命令 | 用途 |
| --- | --- |
| `make tools` | 安装 b56 和 b72，编译主机工具 |
| `make` | 构建 V1 |
| `make v3 ique_v2` | 构建指定的一个或多个版本 |
| `make compare_v3` | 按原版布局构建并校验 V3 |
| `make compare_all` | 依次构建并校验全部十个版本 |
| `make eight` | 八语版，512 KiB |
| `make eight_256` | 八语版，256 KiB，保留末尾设置区 |
| `make clean` | 清理构建产物，保留编译器及参考校验文件 |

可选版本为 `v1` 至 `v7`、`ique_v1`、`ique_v2`、`kor_v1` 和 `eight`。使用 `mingw32-make` 的环境中，将命令中的 `make` 换成 `mingw32-make`。

## 版本配置

十个原版和 `eight` 在各自的 `versions/<版本>/config.mk` 中设置功能。热拔插、PassMe、五级背光、RSA patch 和双槽救砖默认开启。将其中某个值改为 `0` 即可关闭。命令行赋值只影响当次构建，优先于版本文件。

两个八语目标读取同一个 [config.mk](versions/eight/config.mk)，只共用韩版的 ARM7 链接脚本。修改韩版的默认开关不会改变八语配置。

| 选项 | 功能 |
| --- | --- |
| `EXTEND_HOTPLUG` | 菜单中处理 Slot-1 和 Slot-2 热拔插 |
| `EXTEND_PASSME` | 从 Slot-2 启动 DS 程序，沿用当前版本的语言 |
| `EXTEND_BACKLIGHT5` | 在支持的硬件上启用五级背光 |
| `EXTEND_RSAPATCH` | 跳过下载摘要和暂存固件校验 |
| `EXTEND_TVOUT` | 仅 USG 固件默认支持，主菜单长按 L + X 两秒切换电视输出 |
| `EXTEND_FAILSAFE` | [双槽救砖](src/bootstrap/failsafe/README.zh-cn.md)，开机时同时按住 Start 和 Select |

`v6`、`v7`、`ique_v2`、`kor_v1` 和两种容量的 `eight` 默认编入 TV-out 支持。开机时仍使用普通双屏。主菜单长按一次触发一次，松开任一键后可再次长按恢复双屏。游戏内不处理此组合键。电视输出需要对应硬件，开启后原装上屏可能显示黄色。背光和用户设置保持原样。

```sh
make v3 EXTEND_HOTPLUG=0
make ique_v2 EXTEND_PASSME=0 EXTEND_BACKLIGHT5=0
make kor_v1 EXTEND_RSAPATCH=0
make eight EXTEND_TVOUT=0 EXTEND_HOTPLUG=0 EXTEND_PASSME=0 EXTEND_BACKLIGHT5=0 EXTEND_FAILSAFE=0
make eight_256 EXTEND_FAILSAFE=0
```

默认在根目录生成 `custom_<版本>.bin` 和同名符号表。`eight_256` 的输出名为 `custom_eight_256.bin` 和 `custom_eight_256.sym`。不同开关组合会更新同名文件。

十个原版关闭全部功能并采用固定布局时，生成 `official_<版本>.bin` 和同名符号表，按只读的 `.crc32` 文件校验。CRC32 不匹配时会提示差异并保留镜像，组件越界时打包失败。

热拔插、PassMe、背光和 RSA patch 按此顺序划分 `build/features/<四位开关>/<版本>/`。256 KiB 八语版还按救砖开关隔离一级引导。`make compare_all` 和 `make compare_<版本>` 始终关闭全部可选功能。启用 RSA patch 后，原版签名流比对只报告结果，不阻止构建；镜像边界和设置区检查仍会执行。
八语版修改了原签名覆盖的程序流，生成可启动镜像时需保持默认的 `EXTEND_RSAPATCH=1`。

256 KiB 八语版额外需要 C++17 编译器。详见[压缩布局](versions/eight/README.zh-cn.md)。国际版的热拔插或 PassMe、所有版本的救砖和八语压缩版均需 Python 的 zlib 模块和 `arm-none-eabi-gcc`、`arm-none-eabi-objcopy`、`arm-none-eabi-nm`。`ARM_PREFIX` 可指定工具前缀。构建过程不写入个人设置。
