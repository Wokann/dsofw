.include "include/firmware.inc"

.text
@ 按 IE/IF 选择并应答 IRQ，再调用对应回调。
@ Select and acknowledge an enabled IRQ, then dispatch its callback.
.arm
.global Arm9DispatchIrq
.type Arm9DispatchIrq,@function
Arm9DispatchIrq:
	stmdb sp!,{lr}
	mov r12,#0x4000000
	add r12,r12,#0x210
	ldr r1,[r12,#-0x8]
	cmp r1,#0x0
	ldmeqia sp!,{pc}
	ldmia r12,{r1,r2}
	ands r1,r1,r2
	ldmeqia sp!,{pc}
	mov r3,#0x80000000
Arm9FindPendingIrq:
	clz r0,r1
	bics r1,r1,r3, lsr r0
	bne Arm9FindPendingIrq
	mov r1,r3, lsr r0
	str r1,[r12,#0x4]
	rsbs r0,r0,#0x1f
	ldr r1,Arm9IrqHandlersPtr
	ldr r0,[r1,r0,lsl #0x2]
	ldr lr,Arm9IrqReturnContinuationPtr
	bx r0
Arm9IrqHandlersPtr:	.word Arm9IrqHandlers
Arm9IrqReturnContinuationPtr:	.word Arm9IrqReturnContinuation
@ 中断回调返回后处理待执行状态，必要时保存并切换执行上下文。
@ After the IRQ callback, process pending state and save/switch context when needed.
.global Arm9IrqReturnContinuation
.type Arm9IrqReturnContinuation,@function
Arm9IrqReturnContinuation:
	ldr r12,DtcmRuntimeStartPtr
	ldrh r3,[r12,#0x0]
	mov r0,#0x0
	cmp r3,#0x0
	beq Arm9CheckReschedule
	strh r0,[r12,#0x0]
	ldr r12,SchedulerPtr
	mov r1,#0x1
	strh r1,[r12,#0x0]
	ldr r12,[r12,#0xc]
	mov r2,#0x1
Arm9WakeIrqWaiters:
	cmp r12,#0x0
	beq Arm9CheckReschedule
	ldr r0,[r12,#0x6c]
	tst r3,r1, lsl r0
	strne r2,[r12,#0x64]
	ldr r12,[r12,#0x68]
	b Arm9WakeIrqWaiters
Arm9CheckReschedule:
	ldr r12,SchedulerPtr
	ldrh r1,[r12,#0x0]
	cmp r1,#0x0
	ldreq pc,[sp],#0x4
	mov r1,#0x0
	strh r1,[r12,#0x0]
	mov r3,#0xd2
	msr cpsr_c,r3
	add r2,r12,#0xc
	ldr r1,[r2,#0x0]
Arm9FindReadyThread:
	cmp r1,#0x0
	ldrneh r0,[r1,#0x64]
	cmpne r0,#0x1
	ldrne r1,[r1,#0x68]
	bne Arm9FindReadyThread
	cmp r1,#0x0
	bne Arm9CheckThreadSwitch
Arm9ReturnFromIrq:
	mov r3,#0x92
	msr cpsr_c,r3
	ldr pc,[sp],#0x4
Arm9CheckThreadSwitch:
	ldr r0,[r12,#0x8]
	cmp r1,r0
	beq Arm9ReturnFromIrq
	ldr r3,[r12,#0x10]
	cmp r3,#0x0
	beq Arm9SaveInterruptedThread
	stmdb sp!,{r0,r1,r12}
	mov lr,pc
	bx r3
	ldmia sp!,{r0,r1,r12}
Arm9SaveInterruptedThread:
	str r1,[r12,#0x8]
	mrs r2,spsr
	str r2,[r0,#0x0]!
	stmdb sp!,{r0,r1}
	add r0,r0,#0x0
	add r0,r0,#0x48
	ldr r1,SaveArithmeticContextPtr
	blx r1
	ldmia sp!,{r0,r1}
	ldmib sp!,{r2,r3}
	stmib r0!,{r2,r3}
	ldmib sp!,{r2,r3,r12,lr}
	stmib r0!,{r2,r3,r4,r5,r6,r7,r8,r9,r10,r11,r12,sp,lr}^
	stmib r0!,{lr}
	mov r3,#0xd3
	msr cpsr_c,r3
	stmib r0!,{sp}
	stmdb sp!,{r1}
	add r0,r1,#0x0
	add r0,r0,#0x48
	ldr r1,RestoreArithmeticContextPtr
	blx r1
	ldmia sp!,{r1}
	ldr sp,[r1,#0x44]
	mov r3,#0xd2
	msr cpsr_c,r3
	ldr r2,[r1,#0x0]!
	msr spsr_cf,r2
	ldr lr,[r1,#0x40]
	ldmib r1!,{r0,r1,r2,r3,r4,r5,r6,r7,r8,r9,r10,r11,r12,sp,lr}^
	mov r0,r0
	stmda sp!,{r0,r1,r2,r3,r12,lr}
	ldmia sp!,{pc}
DtcmRuntimeStartPtr:	.word DtcmRuntimeStart
SchedulerPtr:	.word Scheduler
SaveArithmeticContextPtr:	.word SaveArithmeticContext
RestoreArithmeticContextPtr:	.word RestoreArithmeticContext
