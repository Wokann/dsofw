.include "include/firmware.inc"

.text
.thumb
.global Arm9SwiSoftReset
.type Arm9SwiSoftReset,@function
Arm9SwiSoftReset:
    swi 0
    bx lr

.global Arm9SwiWaitByLoop
.type Arm9SwiWaitByLoop,@function
Arm9SwiWaitByLoop:
@ BIOS SWI #03: busy-loop delay. / BIOS SWI #03：忙等待延时。
	swi 0x3
	bx lr

.global Arm9SwiIntrWait
.type Arm9SwiIntrWait,@function
Arm9SwiIntrWait:
	mov r2,#0x0
	swi 0x4
	bx lr

.global Arm9SwiVBlankIntrWait
.type Arm9SwiVBlankIntrWait,@function
Arm9SwiVBlankIntrWait:
@ BIOS SWI #05: wait for VBlank IRQ. / BIOS SWI #05：等待 VBlank 中断。
	mov r2,#0x0
	swi 0x5
	bx lr
.global Arm9SwiHalt
.type Arm9SwiHalt,@function
Arm9SwiHalt:
@ BIOS SWI #06: halt ARM9 until an interrupt. / BIOS SWI #06：使 ARM9 停止至中断发生。
	swi 0x6
	bx lr
.global Arm9SwiDiv
.type Arm9SwiDiv,@function
Arm9SwiDiv:
@ BIOS SWI #09: signed division, returning quotient. / BIOS SWI #09：有符号除法，返回商。
	swi 0x9
	bx lr
.global Arm9SwiMod
.type Arm9SwiMod,@function
Arm9SwiMod:
@ BIOS SWI #09: signed division wrapper returning remainder. / BIOS SWI #09：有符号除法包装，返回余数。
	swi 0x9
	mov r0,r1
	bx lr

.global Arm9SwiCpuSet
.type Arm9SwiCpuSet,@function
Arm9SwiCpuSet:
@ BIOS SWI #0B: CpuSet copy/fill. / BIOS SWI #0B：CpuSet 复制/填充。
	swi 0xb
	bx lr

.global Arm9SwiCpuFastSet
.type Arm9SwiCpuFastSet,@function
Arm9SwiCpuFastSet:
@ BIOS SWI #0C: CpuFastSet copy/fill. / BIOS SWI #0C：CpuFastSet 复制/填充。
	swi 0xc
	bx lr
.global Arm9SwiSqrt
.type Arm9SwiSqrt,@function
Arm9SwiSqrt:
@ BIOS SWI #0D: integer square root. / BIOS SWI #0D：整数平方根。
	swi 0xd
	bx lr

@ ===== function Arm9SwiGetCrc16 =====
.global Arm9SwiGetCrc16
.type Arm9SwiGetCrc16,@function
Arm9SwiGetCrc16:
@ BIOS SWI #0E: CRC-16 service. / BIOS SWI #0E：CRC-16 服务。
	swi 0xe
	bx lr
.global Arm9SwiIsDebugger
.type Arm9SwiIsDebugger,@function
Arm9SwiIsDebugger:
@ BIOS SWI #0F: detect debugger state. / BIOS SWI #0F：检测调试器状态。
	swi 0x0f
	bx lr

.global Arm9SwiBitUnPack
.type Arm9SwiBitUnPack,@function
Arm9SwiBitUnPack:
@ BIOS SWI #10: BitUnPack decoder. / BIOS SWI #10：BitUnPack 解码器。
	swi 0x10
	bx lr
.global Arm9SwiLZ77UnCompWRAM
.type Arm9SwiLZ77UnCompWRAM,@function
Arm9SwiLZ77UnCompWRAM:
@ BIOS SWI #11: decompress LZ77 into WRAM. / BIOS SWI #11：向 WRAM 解压 LZ77。
	swi 0x11
	bx lr
.global Arm9SwiLZ77UnCompVRAM
.type Arm9SwiLZ77UnCompVRAM,@function
Arm9SwiLZ77UnCompVRAM:
@ BIOS SWI #12: decompress LZ77 into VRAM. / BIOS SWI #12：向 VRAM 解压 LZ77。
	swi 0x12
	bx lr

.global Arm9SwiHuffUnComp
.type Arm9SwiHuffUnComp,@function
Arm9SwiHuffUnComp:
@ BIOS SWI #13: Huffman decoder. / BIOS SWI #13：Huffman 解码器。
	swi 0x13
	bx lr
.global Arm9SwiRLUnCompWRAM
.type Arm9SwiRLUnCompWRAM,@function
Arm9SwiRLUnCompWRAM:
@ BIOS SWI #14: decompress run-length data into WRAM. / BIOS SWI #14：向 WRAM 解压游程编码数据。
	swi 0x14
	bx lr
.global Arm9SwiRLUnCompVRAM
.type Arm9SwiRLUnCompVRAM,@function
Arm9SwiRLUnCompVRAM:
@ BIOS SWI #15: decompress run-length data into VRAM. / BIOS SWI #15：向 VRAM 解压游程编码数据。
	swi 0x15
	bx lr

.balign 4, 0
.arm
@ 先复制初始化代码/数据，再清零各段尾部和主 BSS；源区随后可复用。
@ Copy initialized code/data, then clear per-segment tails and main BSS.
.global Arm9InitializeDataAndBss
.type Arm9InitializeDataAndBss,@function
Arm9InitializeDataAndBss:
    ldr r0,CrtInitTablePointer
    ldr r1,[r0,#0x0]
    ldr r2,[r0,#0x4]
    ldr r3,[r0,#0x8]
CrtNextCopy:
    cmp r1,r2
    beq CrtMainBss
    ldr r4,[r1],#0x4
    ldr r5,[r1],#0x4
    add r6,r4,r5
CrtCopyWords:
    cmp r4,r6
    ldrmi r7,[r3],#0x4
    strmi r7,[r4],#0x4
    bmi CrtCopyWords
    ldr r5,[r1],#0x4
    add r6,r4,r5
    mov r7,#0x0
CrtClearCopyTail:
    cmp r4,r6
    strcc r7,[r4],#0x4
    bcc CrtClearCopyTail
    beq CrtNextCopy
CrtMainBss:
    ldr r4,[r0,#0xc]
    ldr r6,[r0,#0x10]
    mov r7,#0x0
CrtClearMainBss:
    cmp r4,r6
    strcc r7,[r4],#0x4
    bcc CrtClearMainBss
    b CrtInitReturn
CrtInitTablePointer:	.word Arm9CrtDataInitTable
CrtInitReturn:
    bx lr
@ Configures ARM9 CP15 control/cache state before C/C++ runtime setup.
@ 在 C/C++ 运行时建立前配置 ARM9 的 CP15 控制与缓存状态。
@ Programs the fixed ARM946 CP15 control, MPU-region and cache-access state.
@ 写入固定的 ARM946 CP15 控制、MPU 区域与缓存访问状态。
.global Arm9ConfigureCp15
.type Arm9ConfigureCp15,@function
Arm9ConfigureCp15:
	mrc p15, 0x0, r0, c1, c0, 0x0
	ldr r1,Cp15ControlDisableMask
	bic r0, r0, r1
	mcr p15, 0x0, r0, c1, c0, 0x0
	mov r0,#0x0
	mcr p15, 0x0, r0, c7, c5, 0x0
	mcr p15, 0x0, r0, c7, c6, 0x0
	mcr p15, 0x0, r0, c7, c10, 0x4
	ldr r0,Cp15MpuRegion0Config
	mcr p15, 0x0, r0, c6, c0, 0x0
	ldr r0,Cp15MpuRegion1Config
	mcr p15, 0x0, r0, c6, c1, 0x0
	ldr r0,Cp15MpuRegion3Config
	mcr p15, 0x0, r0, c6, c3, 0x0
	ldr r0,Cp15MpuRegion4Base
	orr r0, r0,#0x1A
	orr r0, r0,#0x1
	mcr p15, 0x0, r0, c6, c4, 0x0
	ldr r0,Cp15MpuRegion5Config
	mcr p15, 0x0, r0, c6, c5, 0x0
	ldr r0,Cp15MpuRegion6Config
	mcr p15, 0x0, r0, c6, c6, 0x0
	ldr r0,Cp15MpuRegion7Config
	mcr p15, 0x0, r0, c6, c7, 0x0
	mov r0,#0x20
	mcr p15, 0x0, r0, c9, c1, 0x1
	ldr r0,Cp15MpuRegion4Base
	orr r0, r0,#0xA
	mcr p15, 0x0, r0, c9, c1, 0x0
	mov r0,#0x42
	mcr p15, 0x0, r0, c2, c0, 0x1
	mov r0,#0x42
	mcr p15, 0x0, r0, c2, c0, 0x0
	mov r0,#0x2
	mcr p15, 0x0, r0, c3, c0, 0x0
	ldr r0,Cp15InstructionAccessConfig
	mcr p15, 0x0, r0, c5, c0, 0x3
	ldr r0,Cp15DataAccessConfig
	mcr p15, 0x0, r0, c5, c0, 0x2
	mrc p15, 0x0, r0, c1, c0, 0x0
	ldr r1,Cp15ControlEnableMask
	orr r0, r0, r1
	mcr p15, 0x0, r0, c1, c0, 0x0
	bx lr

Cp15ControlDisableMask:       .word 0x000F9005
Cp15MpuRegion0Config:         .word 0x04000033
Cp15MpuRegion1Config:         .word 0x0200002B
Cp15MpuRegion3Config:         .word 0x08000035
Cp15MpuRegion4Base:           .word DtcmRuntimeStart
Cp15MpuRegion5Config:         .word 0x0100002F
Cp15MpuRegion6Config:         .word 0xFFFF001D
Cp15MpuRegion7Config:         .word 0x027FF017
Cp15InstructionAccessConfig:  .word 0x05100011
Cp15DataAccessConfig:         .word 0x15111011
Cp15ControlEnableMask:        .word 0x0005707D
