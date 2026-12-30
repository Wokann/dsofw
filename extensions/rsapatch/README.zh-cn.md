# extend/rsapatch

本分支只提供 `EXTEND_RSAPATCH`。默认开启时，下载数据摘要检查直接返回成功；神游版和韩版的暂存固件签名检查直接返回。国际版没有后一处检查函数。设为 `0` 时构建对应版本的原版固件。

## 编译

按[原版构建说明](../../INSTALL.zh-cn.md)准备工具，直接选择 `v1` 至 `v7`（256 KiB）或 `ique_v1`、`ique_v2`、`kor_v1`（512 KiB）。

| 命令 | 结果 |
| --- | --- |
| `make v6` 或 `make v6 EXTEND_RSAPATCH=1` | 带 RSA patch 的 `custom_v6.bin` 和 `custom_v6.sym` |
| `make v6 EXTEND_RSAPATCH=0` | 固定布局的 `official_v6.bin` 和 `official_v6.sym` |
| `make -j8 ique_v2` | 神游 DS Lite，512 KiB |
| `make -j8 FIRMWARE=kor_v1 all` | 韩版，512 KiB |
| `make compare_all` | 关闭 RSA patch，校验全部十个原版 |

功能构建的中间文件位于 `build/rsapatch/<版本>/`，与原版构建目录分开。显式使用 `EXTEND_RSAPATCH=0 LAYOUT=auto` 时会生成同名的 `custom_<版本>` 文件，并覆盖该版本此前的功能构建输出。构建不会写入设备的 Wi-Fi 或用户设置。

## 布局与检查

国际版沿用相应原版的 256 KiB 容量，使用工具内置的压缩选项。神游版和韩版保留 512 KiB 容量，将扩展的常驻代码由启动复制表搬到独立内存区，并为原界面和无线程序保留常驻接口位置。

构建检查双核链接范围、压缩流边界、镜像容量和末尾设置区。神游版和韩版会报告 RSA 输入块是否符合原版摘要、镜像块是否与输入相同；这两项仅作提示，不阻止 RSA patch 构建。启用此功能后，暂存程序流可以不同于原版的签名流。
