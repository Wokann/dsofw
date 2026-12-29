# `official_v1` 组件清单

[English README](README.md)

本目录可独立构建十种零售固件。请在本目录运行 GNU Make，准备好 兼容 GCC 的 C99 主机编译器、Python 3 和 MSYS2 的命令行工具。首次构建会将所需的 Metrowerks 工具安装到 `tools/mwccarm/`。已有安装包时，可参考[构建说明](BUILD.zh-cn.md)离线安装。

`make compare_v3` 构建并校验 V3，`make compare_all` 依次校验全部十个版本。`make clean` 清理本目录的构建产物，保留编译器和校验文件。

在本目录运行 `make v1` 至 `make v7`、`make ique_v1`、`make ique_v2` 或 `make kor_v1`，也可一次指定多个目标，例如
`make v1 v2 v3`。单独运行 `make` 默认构建 V1。

可单独运行 `make tools` 安装编译器并编译主机工具、`make graphics` 转换图形和字体、`make sounds` 生成采样库。可用 `FIRMWARE=kor_v1` 选择韩版资源。

每个镜像旁会生成同名符号表，例如 `official_v2.sym`。它合并了 `build/v2/` 下两颗 CPU 的
`.xMAP` 文件，按运行地址排序。同名符号若对应不同地址，名称末尾会附上各自的地址。

V1–V7、神游 V1、V2 和韩版 V1 共用源码。各版的 ARM9 和 ARM7 链接脚本选择要编译的文件并排列各段。

各版本的 `config.mk` 指定 `FW_REGION`，并且只启用本区域的版本宏。
[include/config.h](include/config.h) 据此定义机型宏 `NTR` 或 `USG`。
例如，神游 V1 使用 `FW_REGION == IQUE` 和 `FW_IQUE_VERSION == 1`。

| 区域 | 版本宏 | `NTR`（初代 DS） | `USG`（DS Lite） |
| --- | --- | --- | --- |
| 国际版 `INTL` | `FW_INTL_VERSION` | V1–V5 | V6–V7 |
| 神游版 `IQUE` | `FW_IQUE_VERSION` | V1 | V2 |
| 韩版 `KOR` | `FW_KOR_VERSION` | — | V1 |

中间文件按版本分别存放，例如 `build/v6/`。默认构建采用各版本的固定布局，并使用对应的只读 CRC32 文件校验镜像。CRC32 不一致仅作提示，不影响镜像生成或后续版本的构建。

### 自定义构建

修改源码或资源后，运行 `make v2 LAYOUT=auto` 即可生成 `custom_v2.bin` 和 `custom_v2.sym`。
十个版本共用[自动布局](layout_auto.ld)。打包时根据压缩后的实际大小依次排布 P1 之后的组件，跳过原版 CRC 校验。
运行 `make v2` 即可恢复固定布局。

[ARM9](versions/v1/arm9.lcf) 和 [ARM7](versions/v1/arm7.lcf) 指定 C 和汇编代码段在各组件中的排列顺序，
[`versions/v1/layout.ld`](versions/v1/layout.ld) 指定各组件在 Flash 中的物理偏移。

| 组件 | 运行地址 | 原始组件长度 |
| --- | --- | --- |
| H | 固件头 | `0x180` |
| P1 | `0x02320000` | `0x111C4` |
| P2 | `0x037FA800` | `0x89A0` |
| P3 | `0x023591A0` | `0x1AB60` |
| P4 | `0x02300200` | `0x106AC` |
| P5 | `0x0239F0E0` | `0x3A7A0` |
