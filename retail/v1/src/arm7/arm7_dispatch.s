.include "include/firmware.inc"

.text
.arm

@ 取已启用的待处理中断，清除请求并调用对应回调。
@ Select an enabled pending IRQ, acknowledge it and call its registered handler.
.global Arm7DispatchIrq
.type Arm7DispatchIrq,@function
Arm7DispatchIrq:
	stmdb sp!,{lr}
	mov r12,#0x4000000
	add r12,r12,#0x210
	ldr r1,[r12,#-0x8]
	cmp r1,#0x0
	ldmeqia sp!,{pc}
	ldmia r12,{r1,r2}
	ands r1,r1,r2
	ldmeqia sp!,{pc}
	mov r3,#0x1
	mov r0,#0x0
Arm7FindPendingIrq:
	ands r2,r1,r3, lsl r0
	addeq r0,r0,#0x1
	beq Arm7FindPendingIrq
	str r2,[r12,#0x4]
	ldr r1,Arm7IrqHandlersPtr
	ldr r0,[r1,r0,lsl #0x2]
	ldr lr,Arm7IrqReturnContinuationPtr
	bx r0
Arm7IrqHandlersPtr:	.word Arm7IrqHandlers
Arm7IrqReturnContinuationPtr:	.word Arm7IrqReturnContinuation
@ 中断回调返回后处理待执行状态，必要时保存并切换执行上下文。
@ After the IRQ callback, process pending state and save/switch context when needed.
.global Arm7IrqReturnContinuation
.type Arm7IrqReturnContinuation,@function
Arm7IrqReturnContinuation:
	ldr r12,Arm7IrqWaitersPtr
	ldrh r3,[r12,#0x0]
	mov r0,#0x0
	cmp r3,#0x0
	beq Arm7CheckReschedule
	strh r0,[r12,#0x0]
	ldr r12,Arm7SchedulerPtr
	mov r1,#0x1
	strh r1,[r12,#0x0]
	ldr r12,[r12,#0xc]
	mov r2,#0x1
Arm7WakeIrqWaiters:
	cmp r12,#0x0
	beq Arm7CheckReschedule
	ldr r0,[r12,#0x50]
	tst r3,r1, lsl r0
	strne r2,[r12,#0x48]
	ldr r12,[r12,#0x4c]
	b Arm7WakeIrqWaiters
Arm7CheckReschedule:
	ldr r12,Arm7SchedulerPtr
	ldrh r1,[r12,#0x0]
	cmp r1,#0x0
	ldreq pc,[sp],#0x4
	mov r1,#0x0
	strh r1,[r12,#0x0]
	mov r3,#0xd2
	msr cpsr_c,r3
	add r2,r12,#0xc
	ldr r1,[r2,#0x0]
Arm7FindReadyThread:
	cmp r1,#0x0
	ldrneh r0,[r1,#0x48]
	cmpne r0,#0x1
	ldrne r1,[r1,#0x4c]
	bne Arm7FindReadyThread
	cmp r1,#0x0
	bne Arm7CheckThreadSwitch
Arm7ReturnFromIrq:
	mov r3,#0x92
	msr cpsr_c,r3
	ldr pc,[sp],#0x4
Arm7CheckThreadSwitch:
	ldr r0,[r12,#0x8]
	cmp r1,r0
	beq Arm7ReturnFromIrq
	ldr r3,[r12,#0x10]
	cmp r3,#0x0
	beq Arm7SaveInterruptedThread
	stmdb sp!,{r0,r1,r12}
	mov lr,pc
	bx r3
	ldmia sp!,{r0,r1,r12}
Arm7SaveInterruptedThread:
	str r1,[r12,#0x8]
	mrs r2,spsr
	str r2,[r0,#0x0]!
	ldmib sp!,{r2,r3}
	stmib r0!,{r2,r3}
	ldmib sp!,{r2,r3,r12,lr}
	stmib r0!,{r2,r3,r4,r5,r6,r7,r8,r9,r10,r11,r12,sp,lr}^
	stmib r0!,{lr}
	mov r3,#0xd3
	msr cpsr_c,r3
	stmib r0!,{sp}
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
Arm7IrqWaitersPtr:	.word Arm7IrqWaiters
Arm7SchedulerPtr:	.word Arm7Scheduler
