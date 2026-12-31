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
| `make v3 LAYOUT=auto` | 根据压缩后的组件大小自动排布 |
| `make clean` | 清理构建产物，保留编译器及参考校验文件 |

可选版本为 `v1` 至 `v7`、`ique_v1`、`ique_v2` 和 `kor_v1`。使用 `mingw32-make` 的环境中，将命令中的 `make` 换成 `mingw32-make`。

## DS Lite 电视输出

`v6`、`v7`、`ique_v2` 和 `kor_v1` 默认启用 `EXTEND_TVOUT`。例如，`make v6` 生成 `custom_v6.bin` 和 `custom_v6.sym`，中间文件位于 `build/tvout/v6/`。`make v6 EXTEND_TVOUT=0` 或 `make compare_v6` 构建原版。NTR 固件不支持该选项。

每次开机均使用普通双屏。在主菜单连续按住 **L + Select** 约两秒（120 帧）切换电视输出。松开任一键再按住两秒可切回双屏。组合键仅在主菜单生效，选择不写入用户设置。电视输出需要对应硬件，开启时上屏信号线改作视频输出，原装上屏可能显示黄色。固件不调整背光。

## 原版构建

镜像和同名符号表生成在仓库根目录，中间文件位于 `build/<版本>/`。
默认构建生成 `official_v3.bin` 和 `official_v3.sym` 等文件，按对应的只读 `.crc32` 文件校验。
CRC32 不匹配时会提示差异并保留镜像，组件越界会导致打包失败。

自定义构建生成 `custom_v3.bin` 和 `custom_v3.sym` 等文件，跳过原版 CRC32 比较。
自动布局只调整组件在 Flash 中的位置，镜像容量和运行内存限制仍然适用。
