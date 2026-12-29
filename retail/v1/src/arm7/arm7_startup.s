.include "include/firmware.inc"

@ ARM7 mode stack sizes. / ARM7 各模式栈大小。
.global Arm7SystemStackSize
.equ Arm7SystemStackSize, 0x400
.global Arm7IrqStackSize
.equ Arm7IrqStackSize, 0x200

.text
@ ARM7 入口：关中断、清理 ARM7 WRAM、建立各模式栈后转入服务代码。
@ ARM7 entry: masks IRQs, clears ARM7 WRAM, sets mode stacks, then enters services.
.arm
.global Arm7ResetBootstrap
.type Arm7ResetBootstrap,@function
Arm7ResetBootstrap:
	mov r12,#0x4000000
	str r12,[r12,#0x208]	@ REG_IME = 0
	ldr r1,BootWramClearStart
	mov r0,#0x3800000
	cmp r0,r1
	movpl r1,r0
	ldr r2,BootWramClearEnd
	mov r0,#0x0
ClearWramTail:
	cmp r1,r2
	stmltia r1!,{r0}
	blt ClearWramTail
	mov r0,#0x13
	msr cpsr_c,r0
	ldr sp,BootSvcStackTop
	mov r0,#0x12
	msr cpsr_c,r0
	ldr r0,BootIrqStackTop
	mov sp,r0
	ldr r1,BootIrqStackBytes
	sub r1,r0,r1
	mov r0,#0x1f
	msr cpsr_cxsf,r0
	sub sp,r1,#0x4
	bl Arm7InitializeDataAndBss
	bl TestMainRamMirror
	ldr r1,BiosIrqVector
	ldr r0,Arm7IrqEntry
	str r0,[r1,#0x0]
	bl Arm7InitRuntimeState
	bl NitroSpStartUp
	bl EnterArm7Initializers
	@ Returning from the boot state machine starts the two-CPU handoff.
	@ 启动状态机返回时，经 LR 进入双 CPU 交接流程。
	ldr r1,Arm7BootMain
	ldr lr,Arm7BootReturn
	bx r1
BootWramClearStart:	.word Arm7BssEnd
BootWramClearEnd:	.word 0x0380FF00
BootSvcStackTop:	.word 0x0380FFC0
BootIrqStackTop:	.word 0x0380FF80
BootIrqStackBytes:	.word Arm7IrqStackSize
BiosIrqVector:	.word Bios7IrqHandlerSlot
Arm7IrqEntry:	.word Arm7DispatchIrq
Arm7BootMain:	.word RunBootTransferStateMachine
Arm7BootReturn:	.word SyncAndEnterArm7Program

.global EnterArm7Initializers
.type EnterArm7Initializers,@function
EnterArm7Initializers:
	ldr r12,Arm7InitializerWalker
	bx r12
Arm7InitializerWalker:	.word RunFunctionPointerList

@ 执行复制表并将 BSS 清零，结构与标准 CRT 初始化相符。
@ Applies the copy table and clears BSS, matching standard CRT initialization.
.global Arm7InitializeDataAndBss
.type Arm7InitializeDataAndBss,@function
Arm7InitializeDataAndBss:
	ldr r0,Arm7DataInitRecord
	ldr r1,[r0,#0x0]
	ldr r2,[r0,#0x4]
	ldr r3,[r0,#0x8]
NextCopyRecord:
	cmp r1,r2
	beq ClearArm7Bss
	ldr r4,[r1],#0x4
	ldr r5,[r1],#0x4
	add r6,r4,r5
CopyInitializedWords:
	cmp r4,r6
	ldrmi r7,[r3],#0x4
	strmi r7,[r4],#0x4
	bmi CopyInitializedWords
	ldr r5,[r1],#0x4
	add r6,r4,r5
	mov r7,#0x0
ClearRecordBss:
	cmp r4,r6
	strcc r7,[r4],#0x4
	bcc ClearRecordBss
	beq NextCopyRecord
ClearArm7Bss:
	ldr r4,[r0,#0xc]
	ldr r6,[r0,#0x10]
	mov r7,#0x0
ClearArm7BssWord:
	cmp r4,r6
	strcc r7,[r4],#0x4
	bcc ClearArm7BssWord
	b FinishArm7DataInit
Arm7DataInitRecord:	.word Arm7CrtDataInitTable
FinishArm7DataInit:
	bx lr

@ Writes test values at 0x027FFFFA and reads 0x023FFFFA to distinguish the main-RAM mirror.
@ 向 0x027FFFFA 写测试值并从 0x023FFFFA 回读，以区分主 RAM 镜像。
.global TestMainRamMirror
.type TestMainRamMirror,@function
TestMainRamMirror:
	mov r0,#0x1
	mov r1,#0x0
	ldr r2,MemorySizeSlot
	sub r3,r2,#0x400000
TestMirrorPattern:
	strh r1,[r2,#0x0]
	ldrh r12,[r3,#0x0]
	cmp r1,r12
	movne r0,#0x2
	bne StoreMemorySize
	add r1,r1,#0x1
	cmp r1,#0x2
	bne TestMirrorPattern
StoreMemorySize:
	strh r0,[r2,#0x0]
	bx lr
MemorySizeSlot:	.word FirmwareSystemWorkAddress + SystemWorkArm7MemorySizeCheckOffset
