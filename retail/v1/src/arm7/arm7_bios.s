.include "include/firmware.inc"

.text
.thumb

.global Arm7SwiSoftReset
.type Arm7SwiSoftReset,@function
Arm7SwiSoftReset:
	swi 0x0
	bx lr

.global Arm7SwiWaitByLoop
.type Arm7SwiWaitByLoop,@function
Arm7SwiWaitByLoop:
@ BIOS SWI #03: busy-loop delay. / BIOS SWI #03：忙等待延时。
	swi 0x3
	bx lr
@ BIOS SWI #04 veneer: wait for selected IRQ flags; adjacent literal/setup bytes are retained.
@ BIOS SWI #04 包装：等待指定 IRQ 标志；相邻字面量及设置字节保持原样。
.global SwiIntrWaitVeneer
.type SwiIntrWaitVeneer,@function
SwiIntrWaitVeneer:
	ldr r2,SwiIntrWaitRegisterBase
	mov r12,r2
	mov r2,#0x0
	swi 0x4
	bx lr
	.short 0x0000	@ literal alignment / 字面量对齐。
SwiIntrWaitRegisterBase:	.word REG_DISPCNT_A	@ ARM7 I/O register base / ARM7 I/O 寄存器基址。
@ BIOS SWI #05: wait for VBlank IRQ. / BIOS SWI #05：等待 VBlank 中断。
.global Arm7SwiVBlankIntrWait
.type Arm7SwiVBlankIntrWait,@function
Arm7SwiVBlankIntrWait:
	mov r2,#0x0
	swi 0x5
	bx lr

.global Arm7SwiHalt
.type Arm7SwiHalt,@function
Arm7SwiHalt:
@ BIOS SWI #06: halt ARM7 until an interrupt. / BIOS SWI #06：使 ARM7 停止至中断发生。
	swi 0x6
	bx lr
.global SwiStop
.type SwiStop,@function
SwiStop:
@ BIOS SWI #07: enter STOP mode. / BIOS SWI #07：进入 STOP 模式。
	swi 0x7
	bx lr

.global Arm7SwiSoundBias
.type Arm7SwiSoundBias,@function
Arm7SwiSoundBias:
@ BIOS SWI #08: set the sound-bias state passed in r0. / BIOS SWI #08：按 r0 指定的状态设置声音偏置。
	swi 0x8
	bx lr

.global SwiSoundBiasIncrease
.type SwiSoundBiasIncrease,@function
SwiSoundBiasIncrease:
@ BIOS SWI #08 wrapper: request sound-bias increase. / BIOS SWI #08 封装：请求提高声音偏置。
	add r1,r0,#0x0
	mov r0,#0x1
	swi 0x8
	bx lr

.global SwiSoundBiasDecrease
.type SwiSoundBiasDecrease,@function
SwiSoundBiasDecrease:
@ BIOS SWI #08 wrapper: request sound-bias decrease. / BIOS SWI #08 封装：请求降低声音偏置。
	add r1,r0,#0x0
	mov r0,#0x0
	swi 0x8
	bx lr
.global Arm7SwiDiv
.type Arm7SwiDiv,@function
Arm7SwiDiv:
@ BIOS SWI #09: signed division, returning quotient. / BIOS SWI #09：有符号除法，返回商。
	swi 0x9
	bx lr
.global Arm7SwiMod
.type Arm7SwiMod,@function
Arm7SwiMod:
@ BIOS SWI #09 wrapper returning remainder. / BIOS SWI #09 包装：返回余数。
	swi 0x9
	add r0,r1,#0
	bx lr

.global Arm7SwiCpuSet
.type Arm7SwiCpuSet,@function
Arm7SwiCpuSet:
@ BIOS SWI #0B: configurable memory copy/fill. / BIOS SWI #0B：可配置的内存复制/填充。
	swi 0xb
	bx lr

.global Arm7SwiCpuFastSet
.type Arm7SwiCpuFastSet,@function
Arm7SwiCpuFastSet:
@ BIOS SWI #0C: fast 32-byte memory copy/fill. / BIOS SWI #0C：快速 32 字节内存复制/填充。
	swi 0xc
	bx lr
.global Arm7SwiSqrt
.type Arm7SwiSqrt,@function
Arm7SwiSqrt:
@ BIOS SWI #0D: integer square root. / BIOS SWI #0D：整数平方根。
	swi 0xd
	bx lr
.global Arm7SwiGetCrc16
.type Arm7SwiGetCrc16,@function
Arm7SwiGetCrc16:
@ BIOS SWI #0E: calculate CRC-16. / BIOS SWI #0E：计算 CRC-16。
	swi 0xe
	bx lr
.global Arm7SwiIsDebugger
.type Arm7SwiIsDebugger,@function
Arm7SwiIsDebugger:
@ BIOS SWI #0F: detect debugger state. / BIOS SWI #0F：检测调试器状态。
	swi 0x0f
	bx lr
.global Arm7SwiBitUnPack
.type Arm7SwiBitUnPack,@function
Arm7SwiBitUnPack:
@ BIOS SWI #10: unpack bit fields. / BIOS SWI #10：展开位域数据。
	swi 0x10
	bx lr
.global Arm7SwiLZ77UnCompWRAM
.type Arm7SwiLZ77UnCompWRAM,@function
Arm7SwiLZ77UnCompWRAM:
@ BIOS SWI #11: decompress LZ77 into WRAM. / BIOS SWI #11：向 WRAM 解压 LZ77。
	swi 0x11
	bx lr
.global Arm7SwiLZ77UnCompVRAM
.type Arm7SwiLZ77UnCompVRAM,@function
Arm7SwiLZ77UnCompVRAM:
@ BIOS SWI #12: decompress LZ77 into VRAM. / BIOS SWI #12：向 VRAM 解压 LZ77。
	swi 0x12
	bx lr
.global Arm7SwiHuffUnComp
.type Arm7SwiHuffUnComp,@function
Arm7SwiHuffUnComp:
@ BIOS SWI #13: Huffman decompression. / BIOS SWI #13：Huffman 解压。
	swi 0x13
	bx lr
.global Arm7SwiRLUnCompWRAM
.type Arm7SwiRLUnCompWRAM,@function
Arm7SwiRLUnCompWRAM:
@ BIOS SWI #14: decompress run-length data into WRAM. / BIOS SWI #14：向 WRAM 解压游程编码数据。
	swi 0x14
	bx lr
.global Arm7SwiRLUnCompVRAM
.type Arm7SwiRLUnCompVRAM,@function
Arm7SwiRLUnCompVRAM:
@ BIOS SWI #15: decompress run-length data into VRAM. / BIOS SWI #15：向 VRAM 解压游程编码数据。
	swi 0x15
	bx lr
.global SwiGetSineTable
.type SwiGetSineTable,@function
SwiGetSineTable:
@ BIOS SWI #1A: obtain sine-table entry. / BIOS SWI #1A：取得正弦表项。
	swi 0x1a
	bx lr

.global SwiGetPitchTable
.type SwiGetPitchTable,@function
SwiGetPitchTable:
@ BIOS SWI #1B: obtain pitch-table entry. / BIOS SWI #1B：取得音高表项。
	swi 0x1b
	bx lr

.global SwiGetVolumeTable
.type SwiGetVolumeTable,@function
SwiGetVolumeTable:
@ BIOS SWI #1C: obtain volume-table entry. / BIOS SWI #1C：取得音量表项。
	swi 0x1c
	bx lr
