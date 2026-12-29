.include "include/firmware.inc"

.text
.arm
@ Preserve LR in r11 while clearing RAM and moving the ARM7 image if requested.
@ 用 r11 保存返回地址，清理内存，并按启动参数决定是否搬移 ARM7 程序。
.global Arm7ResetStart
.type Arm7ResetStart,@function
Arm7ResetStart:
	mov r11,lr
	ldr r0,MainClearStart
#if FW_REGION == IQUE || FW_REGION == KOR
    @ Leave the staging buffer intact. / 保留暂存区。
    add r1,r0,#0x40000
    bl ClearArm7Range
    add r0,r0,#0x40000
#endif
	ldr r1,MainClearEnd
	bl ClearArm7Range
	ldr r0,SharedClearStart
	ldr r1,SharedClearEnd
	bl ClearArm7Range
	ldr r3,BootParameterSlot
	ldrh r1,[r3,#0x0]
	cmp r1,#0x2
	beq ReturnFromArm7Reset
	ldr r3,BootSharedSlot
	ldr r1,[r3,#0x0]
	cmp r1,#0x0
	beq ReturnFromArm7Reset
	ldr r3,Arm7HeaderBase
	ldr r0,[r3,#(NdsCartHeaderArm7RamAddress - NdsCartHeaderRamAddress)]
	ldr r2,[r3,#(NdsCartHeaderArm7SizeAddress - NdsCartHeaderRamAddress)]
	str r1,[r3,#(NdsCartHeaderArm7RamAddress - NdsCartHeaderRamAddress)]
	bl PxiStart
	ldr r0,RelocatedImageBase
	add r1,r0,#0x40000
	bl ClearArm7Range
ReturnFromArm7Reset:
	bx r11
MainClearStart:
#if FW_REGION == INTL
    .word 0x02300000
#elif FW_REGION == IQUE || FW_REGION == KOR
    .word 0x02280000
#endif
MainClearEnd:	.word 0x023FE800
SharedClearStart:	.word SharedWramStart
SharedClearEnd:	.word PxiStart
BootParameterSlot:	.word FirmwareBootParamAddress
BootSharedSlot:	.word FirmwareBootSharedAddress
Arm7HeaderBase:	.word NdsCartHeaderRamAddress
RelocatedImageBase:	.word 0x022C0000
@ Switch mode stacks and clear the ranges around this WRAM routine. Return via r12.
@ 重设各模式的栈并清理 WRAM 交接代码两侧的内存，经 r12 返回。
.global PrepareArm7HandoffStacks
.type PrepareArm7HandoffStacks,@function
PrepareArm7HandoffStacks:
	mov r12,lr
	mov r0,#0xd3
	msr cpsr_cxsf,r0
	ldr sp,ResetSvcStackTop
	mov lr,#0x0
	msr spsr_cxsf,lr
	mov r0,#0xd2
	msr cpsr_cxsf,r0
	ldr r2,ResetIrqStackTop
	mov sp,r2
	mov lr,#0x0
	msr spsr_cxsf,lr
	mov r0,#0xdf
	msr cpsr_cxsf,r0
	mov r1,#0x200
	sub r1,r2,r1
	mov sp,r1
	ldr r2,ResetWramEnd
	sub r0,r2,#0x600
	mov r1,r2
	bl ClearArm7Range
	sub r0,r2,#0xa00
	@ The final 32-byte store clears the first 8 bytes of the previous routine.
	@ 末次写入覆盖前一段已执行过的复位代码的头 8 字节。
	ldr r1,ResetCodeStart
	bl ClearArm7Range
	ldr r2,ResetSharedPage
	mov r0,r2
	add r1,r2,#0x800
	bl ClearArm7Range
	add r0,r2,#0xd80
	add r1,r0,#0x80
	bl ClearArm7Range
	add r0,r2,#0xf80
	add r1,r0,#0x80
	bl ClearArm7Range
	bx r12
ResetSvcStackTop:	.word 0x0380FFC0
ResetIrqStackTop:	.word 0x0380FF80
ResetWramEnd:	.word Arm7WramEnd
ResetCodeStart:	.word Arm7ResetStart
ResetSharedPage:	.word 0x027FF000

@ 与 ARM9 完成 IPC 握手和内存准备，再跳至 NDS 头指定的 ARM7 入口。
@ Finish IPC handshaking and memory setup, then enter the NDS header's ARM7 entry.
.global SyncAndEnterArm7Program
.type SyncAndEnterArm7Program,@function
SyncAndEnterArm7Program:
	ldr r1,ResetIpcSync
	mov r0,#0x200
	strh r0,[r1,#0x0]
WaitArm9Ready:
	ldrh r0,[r1,#0x0]
	and r0,r0,#0xf
	cmp r0,#0x2
	bne WaitArm9Ready
	bl Arm7ResetStart
	ldr r1,DownloadEntryPointer
	bl CallDownloadEntry
	ldr r1,ResetIpcSync
	mov r0,#0x100
	strh r0,[r1,#0x0]
WaitArm9Transfer:
	ldrh r0,[r1,#0x0]
	and r0,r0,#0xf
	cmp r0,#0x1
	bne WaitArm9Transfer
	bl PrepareArm7HandoffStacks
	ldr r1,ResetIpcSync
	mov r0,#0x0
	strh r0,[r1,#0x0]
WaitArm9Release:
	ldrh r0,[r1,#0x0]
	cmp r0,#0x1
	beq WaitArm9Release
	ldr r3,Arm7HeaderEnd
	ldr r12,[r3,#(NdsCartHeaderArm7EntryAddress - NdsCartHeaderEnd)]
	mov lr,r12
	mov r11,#0x4000000
	ldmdb r11,{r0,r1,r2,r3,r4,r5,r6,r7,r8,r9,r10}
	mov r11,#0x0
	bx r12
ResetIpcSync:	.word REG_IPC_SYNC
DownloadEntryPointer:	.word DownloadEntry
Arm7HeaderEnd:	.word NdsCartHeaderEnd
@ r1 holds the Thumb entry from DownloadEntryPointer. / r1 指向下载程序的 Thumb 入口。
.global CallDownloadEntry
.type CallDownloadEntry,@function
CallDownloadEntry:
	bx r1
@ Clear whole blocks while r0 < r1. / 按 32 字节整块清零，末块可越过 r1。
.global ClearArm7Range
.type ClearArm7Range,@function
ClearArm7Range:
	mov r3,#0x0
	mov r4,r3
	mov r5,r3
	mov r6,r3
	mov r7,r3
	mov r8,r3
	mov r9,r3
	mov r10,r3
ClearNextArm7Block:
	cmp r0,r1
	stmltia r0!,{r3,r4,r5,r6,r7,r8,r9,r10}
	blt ClearNextArm7Block
	bx lr

#ifdef EXTEND_PASSME
@ Private WRAM, above every accepted raw ARM7 destination. No stack or
@ references into the firmware images once relocation begins.
.global Slot2EnterArm7, Slot2EnterArm7End
.type Slot2EnterArm7,@function
Slot2EnterArm7:
    @ The Slot-1 stack helper also resets IRQ vectors, shared locks and
    @ scratch pages. It leaves both the real header and the wait loop intact.
    mov r11,r0
    bl PrepareArm7HandoffStacks
    ldr r0,SharedClearStart
    ldr r1,SharedClearEnd
    bl ClearArm7Range
    @ The stackless path can clear the whole upper range in one pass.
    ldr r1,ResetWramEnd
    sub r0,r1,#0x680
    bl ClearArm7Range
    cmp r11,#0x08000000
    beq Slot2Arm7Ready
    ldr r0,Arm7HeaderBase
    ldr r2,[r0,#0x38]
    ldr r3,[r0,#0x3c]
    ldr r1,RelocatedImageBase
    cmp r2,r1
    blo Slot2ClearStage
Slot2CopyWords:
    ldr r0,[r1],#4
    str r0,[r2],#4
    subs r3,r3,#4
    bne Slot2CopyWords
Slot2ClearStage:
    ldr r0,RelocatedImageBase
    add r1,r0,#0x40000
    bl ClearArm7Range
Slot2Arm7Ready:
    mov r12,r11
    mov r11,#0
    ldr r1,ResetIpcSync
    mov r0,#0xe00
    strh r0,[r1]
    mov r2,#0x1000000
Slot2WaitRelease:
    subs r2,r2,#1
    beq Slot2ParkArm7
    ldrh r0,[r1]
    ands r0,r0,#15
    bne Slot2WaitRelease
    strh r0,[r1]
    mov lr,r12
    bx r12
Slot2ParkArm7:
    swi 0x060000
    b Slot2ParkArm7
Slot2EnterArm7End:
#endif
