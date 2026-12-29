.include "include/firmware.inc"

.text
@ Sets CP15 control-register c1 bit 0. / 置位 CP15 控制寄存器 c1 的 bit 0。
.arm
.global Arm9SetCp15ControlBit0
.type Arm9SetCp15ControlBit0,@function
Arm9SetCp15ControlBit0:
	mrc p15,0x0,r0,c1,c0,0x0
	orr r0,r0,#0x1
	mcr p15,0x0,r0,c1,c0,0x0
	bx lr

@ Clears CP15 control-register c1 bit 0. / 清除 CP15 控制寄存器 c1 的 bit 0。
.global Arm9ClearCp15ControlBit0
.type Arm9ClearCp15ControlBit0,@function
Arm9ClearCp15ControlBit0:
	mrc p15,0x0,r0,c1,c0,0x0
	bic r0,r0,#0x1
	mcr p15,0x0,r0,c1,c0,0x0
	bx lr
@ 链接既有调试入口；保存现场后处理 abort/undef，最后停在等待循环。
@ Chain the saved debug handler; process abort/undef context, then stop in a wait loop.
.global ExceptionEntry
.type ExceptionEntry,@function
ExceptionEntry:
	ldr r12,PreviousExceptionHandlerPtr
	ldr r12,[r12,#0x0]
	cmp r12,#0x0
	movne lr,pc
	bxne r12
	ldr r12,ExceptionStackTop
	stmdb r12!,{r0,r1,r2,r3,sp,lr}
	and r0,sp,#0x1
	mov sp,r12
	mrs r1,cpsr
	and r1,r1,#0x1f
	teq r1,#0x17
	bne CheckUndefinedMode
	bl ProcessException
	b CheckDebugHandler
CheckUndefinedMode:
	teq r1,#0x1b
	bne CheckDebugHandler
	bl ProcessException
CheckDebugHandler:
	ldr r12,PreviousExceptionHandlerPtr
	ldr r12,[r12,#0x0]
	cmp r12,#0x0
WaitWithoutDebugger:
	beq WaitWithoutDebugger
WaitWithDebugger:
	mov r0,r0
	b WaitWithDebugger
@ The two wait loops above bypass this saved frame restore. / 前面两条等待路径都不会执行这段现场恢复。
	ldmia sp!,{r0,r1,r2,r3,r12,lr}
	mov sp,r12
	bx lr
PreviousExceptionHandlerPtr:	.word PreviousExceptionHandler
ExceptionStackTop:	.word ItcmRuntimeStart + 0x8000

@ 先保存异常现场，再调用已注册的用户处理器。
@ Save exception context, then invoke the registered user handler.
.global ProcessException
.type ProcessException,@function
ProcessException:
	stmdb sp!,{lr}
	bl SaveExceptionContext
	bl CallUserExceptionHandler
	ldmia sp!,{lr}
	bx lr

@ 收集通用寄存器、异常栈与各模式的状态，写入 BSS 上下文。
@ Collect registers, exception-stack data and mode state into the BSS context.
.global SaveExceptionContext
.type SaveExceptionContext,@function
SaveExceptionContext:
	ldr r1,ExceptionContextPtr
	mrs r2,cpsr
	str r2,[r1,#0x74]
	str r0,[r1,#0x6c]
	ldr r0,[r12,#0x0]
	str r0,[r1,#0x4]
	ldr r0,[r12,#0x4]
	str r0,[r1,#0x8]
	ldr r0,[r12,#0x8]
	str r0,[r1,#0xc]
	ldr r0,[r12,#0xc]
	str r0,[r1,#0x10]
	ldr r2,[r12,#0x10]
	bic r2,r2,#0x1
	add r0,r1,#0x14
	stmia r0,{r4,r5,r6,r7,r8,r9,r10,r11}
	str r12,[r1,#0x70]
	ldr r0,[r2,#0x0]
	str r0,[r1,#0x64]
	ldr r3,[r2,#0x4]
	str r3,[r1,#0x0]
	ldr r0,[r2,#0x8]
	str r0,[r1,#0x34]
	ldr r0,[r2,#0xc]
	str r0,[r1,#0x40]
	mrs r0,cpsr
	orr r3,r3,#0x80
	bic r3,r3,#0x20
	msr cpsr_cxsf,r3
	str sp,[r1,#0x38]
	str lr,[r1,#0x3c]
	mrs r2,spsr
	str r2,[r1,#0x7c]
	msr cpsr_cxsf,r0
	bx lr
ExceptionContextPtr:	.word ExceptionContext

@ 若已注册，临时启用保护单元并以现场/参数调用用户回调。
@ If registered, enable the MPU for the user callback with context and argument.
.global CallUserExceptionHandler
.type CallUserExceptionHandler,@function
CallUserExceptionHandler:
	stmdb sp!,{lr}
	sub sp,sp,#0x4
	ldr r0,UserExceptionHandlerPtr
	ldr r0,[r0,#0x0]
	cmp r0,#0x0
	addeq sp,sp,#0x4
	ldmeqia sp!,{lr}
	bxeq lr
	mov r0,sp
	ldr r1,SystemModeMasked
	msr cpsr_cxsf,r1
	mov sp,r0
	bl Arm9SetCp15ControlBit0
	ldr r1,UserExceptionArgumentPtr
	ldr r0,UserExceptionHandlerPtr
	ldr r1,[r1,#0x0]
	ldr r2,[r0,#0x0]
	ldr r0,UserExceptionContextPtr
	blx r2
	bl Arm9ClearCp15ControlBit0
	add sp,sp,#0x4
	ldmia sp!,{lr}
	bx lr
UserExceptionHandlerPtr:	.word UserExceptionHandler
SystemModeMasked:	.word 0x0000009F
UserExceptionArgumentPtr:	.word UserExceptionArgument
UserExceptionContextPtr:	.word ExceptionContext
