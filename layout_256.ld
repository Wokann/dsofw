# The first two streams are loaded by the BIOS. P3 marks the archive boundary.
# BIOS 装载前两段，P3 起点为组合压缩包的物理边界。
H fixed 0x000000-0x00017F
P1 fixed 0x000200
P2 auto
P3 fixed 0x002300
P4 auto
P5 auto
