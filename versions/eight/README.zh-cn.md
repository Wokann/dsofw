# 八语言固件

在仓库根目录运行 `make`、`make eight` 或 `make FIRMWARE=eight all`。三种写法都生成 512 KiB 的 `custom_eight.bin` 和符号表 `custom_eight.sym`。中间文件在 `build/eight/`。

`eight` 沿用 `kor_v1` 的机型配置和 ARM7 链接脚本。ARM9 使用本目录的链接脚本，为意大利语和中文消息、神游字库及界面资源分配空间。构建时自动定义内部标记 `FW_EIGHT`，无需额外开关。

链接后检查双核装载范围、工作区和资源边界，打包后检查压缩流、镜像容量和设置区。构建过程不写入个人配置。

运行 `make kor_v1` 可单独构建原版韩版。`make compare_all` 只校验十个原版。工具安装和其余命令见[构建说明](../../INSTALL.zh-cn.md)。
