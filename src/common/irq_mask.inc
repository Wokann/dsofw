.macro DefineIrqControls enable, disable, restore, disableBoth, restoreBoth, mode
@ Return the old CPSR I bit when changing IRQ state. / 改变 IRQ 状态时返回原 CPSR 的 I 位。
.global \enable
.type \enable,@function
\enable:
	mrs r0,cpsr
	bic r1,r0,#0x80
	msr cpsr_c,r1
	and r0,r0,#0x80
	bx lr

.global \disable
.type \disable,@function
\disable:
	mrs r0,cpsr
	orr r1,r0,#0x80
	msr cpsr_c,r1
	and r0,r0,#0x80
	bx lr

.global \restore
.type \restore,@function
\restore:
	mrs r1,cpsr
	bic r2,r1,#0x80
	orr r2,r2,r0
	msr cpsr_c,r2
	and r0,r1,#0x80
	bx lr

@ Save both I and F when masking IRQ and FIQ. / 同时屏蔽 IRQ 和 FIQ 时保存原 I、F 位。
.global \disableBoth
.type \disableBoth,@function
\disableBoth:
	mrs r0,cpsr
	orr r1,r0,#0xc0
	msr cpsr_c,r1
	and r0,r0,#0xc0
	bx lr

.global \restoreBoth
.type \restoreBoth,@function
\restoreBoth:
	mrs r1,cpsr
	bic r2,r1,#0xc0
	orr r2,r2,r0
	msr cpsr_c,r2
	and r0,r1,#0xc0
	bx lr

.global \mode
.type \mode,@function
\mode:
	mrs r0,cpsr
	and r0,r0,#0x1f
	bx lr
.endm
