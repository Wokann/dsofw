.include "include/firmware.inc"

@ Stack parameters shared with the arena and thread code. / 启动、内存区和线程共用的栈参数。
.global SystemStackSize
.equ SystemStackSize, 0
.global IrqStackSize
.equ IrqStackSize, 0x1000
.global IrqStackTopOffset
.equ IrqStackTopOffset, 0x3FC0
.global DtcmStackOffset
.equ DtcmStackOffset, IrqStackTopOffset - ThreadContextSvcStackBytes

@ OBJ tile destinations on the two engines. / 两个显示引擎的 OBJ 图块写入基址。
.global SpriteVramBase
.global SubSpriteVramBase
.equ SubSpriteVramBase, 0x06600000

.text
@ ARM9 bootstrap. / ARM9 引导。

@ ARM9 入口：关中断、建立各模式栈并清零主 RAM。
@ ARM9 entry: masks IRQs, sets mode stacks, then clears main RAM.
.arm
.global Arm9ResetBootstrap
.type Arm9ResetBootstrap,@function
Arm9ResetBootstrap:
	mov r12,#0x4000000
	str r12,[r12,#0x208]	@ REG_IME = 0
	bl Arm9ConfigureCp15
	mov r0,#0x13
	msr cpsr_c,r0
	ldr r0,DtcmBase
	add r0,r0,#IrqStackTopOffset
	mov sp,r0
	mov r0,#0x12
	msr cpsr_c,r0
	ldr r0,DtcmBase
	add r0,r0,#IrqStackTopOffset
	sub r0,r0,#ThreadContextSvcStackBytes
	mov sp,r0
	ldr r1,IrqStackBytes
	sub r1,r0,r1
	mov r0,#0x1f
	msr cpsr_cxsf,r0
	sub sp,r1,#0x4
#if defined(FW_RESIDENT_ABI)
	bl InitializeResidentCode
#else
	bl Arm9InitializeDataAndBss
#endif
	mov r0,#0x0
	ldr r1,DtcmBase
	mov r2,#0x4000
	bl MIi_CpuClear32
	ldr r1,DtcmBase
	add r1,r1,#IrqStackTopOffset
	add r1,r1,#0x3c
	ldr r0,IrqDispatcher
	str r0,[r1,#0x0]
	bl Arm9InitRuntimeState
	bl NitroStartUp
	blx RunInitializers
	ldr r1,MainEntry
	ldr lr,ReturnEntry
	bx r1
DtcmBase:	.word DtcmRuntimeStart
IrqStackBytes:	.word IrqStackSize
IrqDispatcher:	.word Arm9DispatchIrq
MainEntry:	.word FirmwareMainLoop	@ Thumb entry
ReturnEntry:	.word HandoffTarget
#ifdef KEEP_BOOT_RECORDS
@ The BIOS and CRT consume these records by position, outside the call graph.
@ BIOS 和启动代码按位置读取这些记录，链接器不能按普通函数引用关系丢弃它们。
    .word header, Arm9CopyRegions, Arm9InitRecord, Arm9SdkFooter, AlarmEditorUnknown
#if FW_REGION == INTL
    .word ResourceWorkSpace
#else
    .word FirmwareSignature
#endif
#endif
