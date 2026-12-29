# 固件构建

[English](BUILD.md)

## 工具

运行 `make tools` 即可从同一个 [mwccarm.zip](https://decomp.aetias.com/files/mwccarm.zip) 安装两套工具链。
首次构建会自动安装。脚本按 SHA-256 校验文件，保留已匹配的文件。离线安装只需运行一次以下命令。

```sh
python3 tools/get_mwccarm.py --archive path/to/mwccarm.zip
```

`tools/mwccarm/1.2/` 保留压缩包内的目录名。国际版 V1、V2 使用 `b56`。其余版本默认使用 `base`（MWCC b72），
[编译规则](Makefile) 中列出的部分界面、字体和音频文件仍用 b56。
两套工具链中的汇编器、链接器和 DLL 完全相同。

`make tools` 用主机 C 编译器在各自的 `tools/<工具名>/` 目录中生成资源转换、符号导出和 CRC 校验工具。
固件打包使用随附的 `tools/dsfwtool/dsfwtool.exe`。编译器的安装目录不参与版本控制。

`make clean-tools` 调用各工具目录的清理规则。`make clean` 还会删除 `build/`、镜像和符号表，保留编译器、打包工具和只读校验文件。

## 版本和资源

每版的 `versions/<版本>/config.mk` 指定版本宏、容量和校验终点。目录内的 `arm7.lcf` 和 `arm9.lcf` 排列内存段，`layout.ld` 指定 Flash 布局。

图形按用途存放在 `graphics/`，特殊转换参数写在对应目录的 `rules.mk`。主机编译器通过 `-MM -MG` 按版本生成资源依赖，MWCC 负责目标代码编译。`sounds/waves.order` 的行序决定采样编号。消息正文见 `strings/messages/`，两份字符表位于工程根目录。

`make compare_v3`、`make compare_ique_v1` 等目标按固定布局构建并校验指定版本。`make compare_all` 依次检查十个版本。

## 组件和镜像

以 `make v3` 为例，构建按以下顺序进行。

1. `make graphics` 转换 BMP、PAL 和图块映射。`make sounds` 按固定编号将 12 个 WAV 采样合并为 SWAR。整版构建自动处理这些依赖。
2. 使用 MWCC 和 MWASM 生成对象。文本先经 [MWCC 预处理](Makefile)，再由 `textenc` 按两份字符表编码。两颗 CPU 分别使用自己的链接脚本，MWLD 从响应文件读取对象路径。ARM9 输出 H、P1、P3 和 P5，ARM7 输出 P2 和 P4。神游和韩版还包含签名区。
3. 根据 `versions/v3/layout.ld` 打包组件。两份链接映射位于 `build/v3/`，合并的符号表与镜像同名。
4. 检查容量与符号表，并把校准区在内存中填为 FF，计算至该版组件流末端的 CRC32。参考值只从 `official_v3.crc32` 读取。

## 自定义构建

`make v3 LAYOUT=auto` 使用 [layout_auto.ld](layout_auto.ld)，生成 `custom_v3.bin` 和 `custom_v3.sym`。
国际版 P1 从 `0x200` 开始，神游版和韩版从 `0x280` 开始。
两种布局共用编译产物，均检查镜像容量和符号表。固定布局下，CRC32 不一致只提示差异，`make compare_all` 也会保留镜像并继续执行。组件超出布局允许的范围时，打包失败。
自动布局只调整 Flash 中的组件偏移，修改时仍需考虑运行内存限制和硬件兼容性。
