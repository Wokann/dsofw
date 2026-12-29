# extend 版本

`make extend` 或 `make FIRMWARE=extend` 生成 `custom_extend.bin`。此版本基于韩版固件布局，功能开关在 [config.mk](config.mk) 中设置，值只能是 `0` 或 `1`；命令行赋值可覆盖默认值。

`extend/all` 默认开启全部五项；`extend/8_languages`、`extend/hotplug`、`extend/backlight5`、`extend/passme` 和 `extend/rsapatch` 单功能分支仅默认开启各自对应的一项。

| 开关 | 功能 |
| --- | --- |
| `EXTEND_8_LANGUAGES` | 八语言界面与字体 |
| `EXTEND_HOTPLUG` | Slot-1/Slot-2 菜单热拔插检测与重新加载 |
| `EXTEND_BACKLIGHT5` | 五级背光模式 |
| `EXTEND_PASSME` | Slot-2 DS 程序启动路径 |
| `EXTEND_RSAPATCH` | 跳过下载摘要和暂存固件签名校验 |

例如，仅启用八语言：

```sh
make extend EXTEND_8_LANGUAGES=1
```

构建对象按五个开关的组合放在 `build/extend/` 的不同子目录中。根目录的 `custom_extend.bin` 总是对应最近一次构建的配置。

## 256 KiB 压缩镜像

保留 `make extend` 的 512 KiB 输出。额外准备 C++17 主机编译器和 devkitARM，确保 `arm-none-eabi-gcc`、`arm-none-eabi-objcopy` 在 PATH 中。使用以下命令构建当前功能组合的压缩版。

```sh
make -j8 extend_256
```

等价命令为 `make -j8 FIRMWARE=extend LAYOUT=compact all`。输出为 `custom_extend_256.bin` 和 `custom_extend_256.sym`。中间目录为 `build/extend/<五位开关>_256/`。其中的 `reference.bin` 仅供打包校验，不能用作刷写镜像。

### 闪存与启动

- `0x00028–0x0016F` 留给本机 Wi-Fi 校准数据。镜像头的容量字段为 256 KiB，用户设置索引指向 `0x3FE00`。
- `0x00280–0x01FFF` 容纳 BIOS 装载的双核引导程序。`0x02000` 开始是压缩包，包含程序流、其余资源及韩版和可选神游主字库点阵。字符映射表使用差分，其他字体随资源一起无损压缩。
- `0x3FA00–0x3FDFF` 保留给 Wi-Fi 设置，`0x3FE00–0x3FFFF` 保留给两份用户设置。普通构建不写入设备数据。使用已有的 512 KiB 设备数据时，要将末尾 `0x600` 字节对应到新镜像的末尾，不能直接截断旧镜像。
- ARM7 通过 SPI 将压缩包读入 `0x02000000`。ARM9 在 `0x02040000` 复用解码工作区，将 P1–P5 连续还原至 `0x02120000` 起的临时空间。仅在 ARM7 读完后启用低 1 MiB 的数据缓存，双核共享的解压结果不经过该缓存。
- ARM9 将 P1 和 P5 放到链接地址，ARM7 接收 P2。P3、P4 的原格式压缩流暂存于 `[0x02362000, 0x0237E000)`，避开 `0x02314000` 处启动时会清零的工作区。进入设置等界面前，ARM7 先将两条流拷贝到 `0x022C0000`，之后 P3 才会覆盖临时流。
- 构建会检查组件还原、P3/P4 压缩流、双核内存布局、压缩包 CRC32 和末尾预留区。修改 P3 或 P5 链接地址时需同步核对 `include/compact_layout.h` 与 `versions/extend/check_layout.py`。

符号表对应还原后的固件。两段引导程序的符号位于中间目录的 `stage9.elf`、`stage7.elf`。首次启动需要解压，实机耗时尚未测量。
