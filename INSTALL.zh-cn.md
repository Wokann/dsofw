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
| `make v3` | 默认启用 [RSA patch](extensions/rsapatch/README.zh-cn.md)，生成 `custom_v3.bin` 和 `custom_v3.sym` |
| `make v3 EXTEND_RSAPATCH=0` | 构建固定布局的原版 V3 |
| `make v3 EXTEND_RSAPATCH=0 LAYOUT=auto` | 关闭 RSA patch，根据压缩后的组件大小自动排布 |
| `make clean` | 清理构建产物，保留编译器及参考校验文件 |

可选版本为 `v1` 至 `v7`、`ique_v1`、`ique_v2` 和 `kor_v1`。使用 `mingw32-make` 的环境中，将命令中的 `make` 换成 `mingw32-make`。

`EXTEND_RSAPATCH` 默认为 `1`。`compare_*` 始终关闭此功能。

镜像和同名符号表生成在仓库根目录，原版中间文件位于 `build/<版本>/`，功能构建位于 `build/rsapatch/<版本>/`。
关闭功能并使用固定布局时生成 `official_v3.bin` 和 `official_v3.sym` 等文件，按对应的只读 `.crc32` 文件校验。
CRC32 不匹配时会提示差异并保留镜像，组件越界会导致打包失败。

开启功能或关闭功能并选择自动布局时生成 `custom_v3.bin` 和 `custom_v3.sym` 等文件，跳过原版 CRC32 比较。同一版本的两种构建会覆盖同名输出。
自动布局只调整组件在 Flash 中的位置，镜像容量和运行内存限制仍然适用。
