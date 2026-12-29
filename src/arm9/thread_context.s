.include "include/firmware.inc"

.text
.arm
@ r0=上下文，r1=入口，r2=栈顶；保存入口+4/状态，并留出 SVC 栈。
@ r0=context, r1=entry, r2=stack top; save entry+4/state and reserve the SVC stack.
.global Arm9InitThreadContext
.type Arm9InitThreadContext,@function
Arm9InitThreadContext:
	add r1,r1,#0x4
	str r1,[r0,#ThreadContextPcPlus4Offset]
	str r2,[r0,#ThreadContextSvcSpOffset]
	sub r2,r2,#ThreadContextSvcStackBytes
	str r2,[r0,#ThreadContextSpOffset]
	ands r1,r1,#0x1
	movne r1,#0x3f
	moveq r1,#0x1f
	str r1,[r0,#ThreadContextCpsrOffset]
	mov r1,#0x0
	str r1,[r0,#ThreadContextR0Offset]
	str r1,[r0,#0x8]
	str r1,[r0,#0xc]
	str r1,[r0,#0x10]
	str r1,[r0,#0x14]
	str r1,[r0,#0x18]
	str r1,[r0,#0x1c]
	str r1,[r0,#0x20]
	str r1,[r0,#0x24]
	str r1,[r0,#0x28]
	str r1,[r0,#0x2c]
	str r1,[r0,#0x30]
	str r1,[r0,#0x34]
	str r1,[r0,#ThreadContextLrOffset]
	bx lr

@ 保存寄存器及状态；首次返回 0，恢复后从同一返回点返回 1。
@ Save registers/state; return 0 now and 1 from the same return point after restoration.
.global Arm9SaveThreadContext
.type Arm9SaveThreadContext,@function
Arm9SaveThreadContext:
	stmdb sp!,{r0,lr}
	add r0,r0,#ThreadContextArithmeticOffset
	ldr r1,SaveArithmeticContextPtr
	blx r1
	ldmia sp!,{r0,lr}
	add r1,r0,#0x0
	mrs r2,cpsr
	str r2,[r1],#0x4
	mov r0,#0xd3
	msr cpsr_c,r0
	str sp,[r1,#(ThreadContextSvcSpOffset - ThreadContextR0Offset)]
	msr cpsr_c,r2
	mov r0,#0x1
	stmia r1,{r0,r1,r2,r3,r4,r5,r6,r7,r8,r9,r10,r11,r12,sp,lr}
	adr r0,Arm9SaveThreadContextReturn + 4
	str r0,[r1,#(ThreadContextPcPlus4Offset - ThreadContextR0Offset)]
	mov r0,#0x0
Arm9SaveThreadContextReturn:
	bx lr
SaveArithmeticContextPtr:	.word SaveArithmeticContext

@ 以 SVC 模式恢复状态和用户寄存器，再用已存 PC+4 恢复执行。
@ Restore saved state/user registers in SVC mode, then resume via the saved PC+4.
.global Arm9LoadThreadContext
.type Arm9LoadThreadContext,@function
Arm9LoadThreadContext:
	stmdb sp!,{r0,lr}
	add r0,r0,#ThreadContextArithmeticOffset
	ldr r1,RestoreArithmeticContextPtr
	blx r1
	ldmia sp!,{r0,lr}
	mrs r1,cpsr
	bic r1,r1,#0x1f
	orr r1,r1,#0xd3
	msr cpsr_c,r1
	ldr r1,[r0],#0x4
	msr spsr_cxsf,r1
	ldr sp,[r0,#(ThreadContextSvcSpOffset - ThreadContextR0Offset)]
	ldr lr,[r0,#(ThreadContextPcPlus4Offset - ThreadContextR0Offset)]
	ldmia r0,{r0,r1,r2,r3,r4,r5,r6,r7,r8,r9,r10,r11,r12,sp,lr}^
	mov r0,r0
	subs pc,lr,#0x4
RestoreArithmeticContextPtr:	.word RestoreArithmeticContext
