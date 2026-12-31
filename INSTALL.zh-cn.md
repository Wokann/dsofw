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

镜像和同名符号表生成在仓库根目录，中间文件位于 `build/<版本>/`。
默认构建生成 `official_v3.bin` 和 `official_v3.sym` 等文件，按对应的只读 `.crc32` 文件校验。
CRC32 不匹配时会提示差异并保留镜像，组件越界会导致打包失败。

自定义构建生成 `custom_v3.bin` 和 `custom_v3.sym` 等文件，跳过原版 CRC32 比较。
自动布局只调整组件在 Flash 中的位置，镜像容量和运行内存限制仍然适用。

## 256 KiB 实验版

安装支持 C++17 的主机编译器及 devkitARM，将 `arm-none-eabi-gcc` 和
`arm-none-eabi-objcopy` 加入 PATH。以下目标可独立构建。

| 命令 | 输出镜像 |
| --- | --- |
| `make ique_v1_256` | `custom_ique_v1_256.bin` |
| `make ique_v2_256` | `custom_ique_v2_256.bin` |
| `make kor_v1_256` | `custom_kor_v1_256.bin` |

同名 `.sym` 对应还原后的组件。引导程序的符号见 `build/<版本>_256/stage9.elf`
和 `stage7.elf`。该目录中的 512 KiB `reference.bin` 仅供打包时核对压缩流。

`layout_256.ld` 为原签名和双 CPU 引导程序预留空间。自 `0x2000` 起存放程序、
资源和主字库点阵。打包工具优先原样保存点阵（韩版）。空间不足时（神游版），
根据相邻像素和字内位置预测每个像素，再用区间编码无损压缩。
ARM7 按归档长度从 SPI 读取数据，传输时同步计算整包 CRC。首段 64 KB 到齐后，
ARM9 单独校验首段并开始解压程序，越过首段前等待整包校验通过。
ARM9 在 ITCM 中使用临时栈，解压模型和匹配表分时使用 16 KB DTCM。
两核共享的输出区域不使用数据缓存，交接前排空写缓冲。
两项校验均通过后，ARM7 还原 P5 点阵。与此同时，ARM9 继续解包，
只向 P5 写入点阵前后的两段资源。ARM7 为字形模型和调用栈预留 4 KiB。
ARM9 解包和重建共用约 516 KiB 工作区，在 `0x02300000` 重建原格式的 P3、P4
压缩流。两核均完成后才交给原固件。构建时按两种完成顺序逐字节核对 P1–P5，
并核对重建的两段压缩流。

Wi-Fi 接入点区从 `0x3FA00` 开始，两份用户设置分别在 `0x3FE00` 和
`0x3FF00`。输出镜像中的主机校准和设置区尚未配置。实机启动、耗时与设置写回仍待验证。
