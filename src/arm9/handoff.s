.include "include/firmware.inc"

@ Execution address after the loader copies this routine. / 引导程序复制本例程后的执行地址。
.global HandoffTarget
.equ HandoffTarget, 0x023FEE00

.text
.arm
.global HandoffStart
.type HandoffStart,@function
HandoffStart:
	mov r0,#0x0
	mcr p15,0x0,r0,c7,c6,0x0
	ldr r1,HandoffIpcSync
WaitArm7Ready:
	ldrh r0,[r1,#0x0]
	and r0,r0,#0xf
	cmp r0,#0x2
	bne WaitArm7Ready
	mov r0,#0x200
	strh r0,[r1,#0x0]
	ldr r1,HandoffIpcSync
WaitArm7Transfer:
	ldrh r0,[r1,#0x0]
	and r0,r0,#0xf
	cmp r0,#0x1
	bne WaitArm7Transfer
	mov r0,#0x100
	strh r0,[r1,#0x0]
	bl PrepareArm9HandoffStacks
	bl ResetArm9HandoffControl
	ldr r1,HandoffIpcSync
WaitArm7Release:
	ldrh r0,[r1,#0x0]
	and r0,r0,#0xf
	cmp r0,#0x1
	beq WaitArm7Release
#if FW_REGION == INTL || FW_REGION == IQUE
	mov r0,#0x0
#elif FW_REGION == KOR
	ldr r3,HandoffVCount
WaitVCountZero:
	ldrh r0,[r3]
	cmp r0,#0
	bne WaitVCountZero
#endif
	strh r0,[r1,#0x0]
	ldr r3,Arm9HeaderEnd
	ldr r12,[r3,#(NdsCartHeaderArm9EntryAddress - NdsCartHeaderEnd)]
	mov lr,r12
	ldr r11,Arm9RegisterSource
	ldmia r11,{r0,r1,r2,r3,r4,r5,r6,r7,r8,r9,r10}
	mov r11,#0x0
	bx r12
HandoffIpcSync:	.word REG_IPC_SYNC
#if FW_REGION == KOR
HandoffVCount:	.word REG_VCOUNT
#endif
Arm9HeaderEnd:	.word NdsCartHeaderEnd
Arm9RegisterSource:	.word DtcmRuntimeStart

@ Reset CP15 control, invalidate both caches and drain pending writes.
@ 重设 CP15 控制寄存器，使指令和数据缓存失效并排空写缓冲。
.global ResetArm9HandoffControl
.type ResetArm9HandoffControl,@function
ResetArm9HandoffControl:
	ldr r0,HandoffControlValue
	mcr p15,0x0,r0,c1,c0,0x0
	mov r0,#0x0
	mcr p15,0x0,r0,c6,c5,0x0
	mov r0,#0x0
	mcr p15,0x0,r0,c7,c5,0x0
	mcr p15,0x0,r0,c7,c6,0x0
	mcr p15,0x0,r0,c7,c10,0x4
	bx lr
HandoffControlValue:	.word 0x00012078

@ Save the return address in r12 across banked LR changes and TCM clearing.
@ 切换模式会更换 LR，清空 TCM 前先用 r12 保存返回地址。
.global PrepareArm9HandoffStacks
.type PrepareArm9HandoffStacks,@function
PrepareArm9HandoffStacks:
	mov r12,lr
	mov r0,#0xd3
	msr cpsr_cxsf,r0
	ldr r0,HandoffDtcmBase
	add r0,r0,#0x3fc0
	mov sp,r0
	mov lr,#0x0
	msr spsr_cxsf,lr
	mov r0,#0xd2
	msr cpsr_cxsf,r0
	ldr r0,HandoffDtcmBase
	add r0,r0,#0x3fc0
	sub r0,r0,#0x40
	mov sp,r0
	mov lr,#0x0
	msr spsr_cxsf,lr
	ldr r1,HandoffIrqStackSize
	sub r1,r0,r1
	mov r0,#0xdf
	msr cpsr_cxsf,r0
	sub sp,r1,#0x4
	ldr r0,HandoffItcmBase
	mov r1,#0x8000
	bl ClearArm9Tcm
	ldr r0,HandoffDtcmBase
	mov r1,#0x4000
	bl ClearArm9Tcm
	bx r12
HandoffDtcmBase:	.word DtcmRuntimeStart
HandoffIrqStackSize:	.word 0x00001000
HandoffItcmBase:	.word ItcmRuntimeStart

@ r0 = base, r1 = byte count. / r0 为起址，r1 为字节数。
.global ClearArm9Tcm
.type ClearArm9Tcm,@function
ClearArm9Tcm:
	add r2,r0,r1
	mov r1,r1, lsr #0x5
	mov r3,#0x0
	mov r4,r3
	mov r5,r3
	mov r6,r3
	mov r7,r3
	mov r8,r3
	mov r9,r3
	mov r10,r3
ClearNextTcmBlock:
	cmp r0,r2
	stmltia r0!,{r3,r4,r5,r6,r7,r8,r9,r10}
	blt ClearNextTcmBlock
	bx lr

@ The copy stops before this return instruction.
@ 启动代码的复制范围到此为止，不含下面的返回指令。
.global HandoffEnd
HandoffEnd:
	bx lr

#ifdef EXTEND_PASSME
@ Dedicated Slot-2 path. r0 is zero for a card-side loader, otherwise the
@ validated raw ARM9 entry. No C stack or return after switching modes.
.global Slot2EnterArm9
.type Slot2EnterArm9,@function
Slot2EnterArm9:
    mov r11,r0
    mov r0,#0
    mcr p15,0,r0,c7,c10,4
    bl PrepareArm9HandoffStacks
    bl ResetArm9HandoffControl
    @ r11 survives both helpers. Raw images leave P1 before ARM7 clears it.
    movs r12,r11
    ldrne pc,Slot2RawTail
    @ ARM7 has stopped its services and is waiting in WRAM. Discard the
    @ firmware on both sides of this code, using whole 32-byte blocks.
    ldr r0,Slot2FirmwareBase
    ldr r1,Slot2KeepStart
    bic r1,r1,#31
    sub r1,r1,r0
    bl ClearArm9Tcm
    ldr r0,Slot2KeepEnd
    add r0,r0,#31
    bic r0,r0,#31
    ldr r1,Slot2FirmwareEnd
    sub r1,r1,r0
    bl ClearArm9Tcm
    mov r12,#0
    b Slot2TailStart
Slot2RawTail: .word 0x02280000
Slot2FirmwareBase: .word 0x02300000
Slot2KeepStart: .word ClearArm9Tcm
Slot2KeepEnd: .word Slot2TailEnd
Slot2FirmwareEnd: .word 0x023ff000

@ For cards use the resident copy. For raw images execute the same tail from
@ the gap below UI BSS, since ARM7 can replace P1 during phase E.
.global Slot2TailStart, Slot2TailEnd
Slot2TailStart:
    ldr r1,Slot2Ipc
    cmp r12,#0
    bne Slot2Publish
    ldr r9,Slot2Arm9Entry
    ldr r12,Slot2Loop
    adr r0,Slot2WaitCode
    ldmia r0,{r2,r3}
    stmia r12,{r2,r3}
    str r12,[r9]
Slot2Publish:
    mov r0,#0
    mcr p15,0,r0,c7,c10,4
    mcr p15,0,r0,c7,c5,0
    mov r0,#0xe00
    strh r0,[r1]
    mov r2,#0x1000000
Slot2WaitArm7:
    subs r2,r2,#1
    beq Slot2BadRead
    ldrh r0,[r1]
    and r0,r0,#15
    cmp r0,#15
    beq Slot2BadRead
    cmp r0,#14
    bne Slot2WaitArm7
    mov r0,#0
    strh r0,[r1]
    mov r2,#0x1000000
Slot2WaitArm7Exit:
    subs r2,r2,#1
    beq Slot2BadRead
    ldrh r0,[r1]
    and r0,r0,#15
    cmp r0,#15
    beq Slot2BadRead
    cmp r0,#14
    beq Slot2WaitArm7Exit
    mov lr,r12
    bx r12
Slot2BadRead:
    mov r0,#0xf00
    strh r0,[r1]
Slot2ParkArm9:
    mcr p15,0,r0,c7,c0,4
    b Slot2ParkArm9
Slot2WaitCode:
    mov r0,r0
    ldr pc,[r9]
Slot2Ipc: .word REG_IPC_SYNC
Slot2Arm9Entry: .word NdsCartHeaderArm9EntryAddress
Slot2Loop: .word NdsCartHeaderRamAddress + 0x170
Slot2TailEnd:
#endif
