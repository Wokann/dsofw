.include "src/common/irq_mask.inc"

.text
.arm
DefineIrqControls Arm9EnableIrqReturnPriorMask,\
                  Arm9DisableIrqReturnPriorMask,\
                  Arm9RestoreIrqMask,\
                  Arm9DisableIrqFiqReturnPriorMasks,\
                  Arm9RestoreIrqFiqMasks,\
                  Arm9GetProcessorMode

@ ARM946 CP15 wait-for-interrupt helper. / ARM946 CP15 等待中断帮助例程。
.global Arm9WaitForInterrupt
.type Arm9WaitForInterrupt,@function
Arm9WaitForInterrupt:
	mov r0,#0x0
	mcr p15,0x0,r0,c7,c0,0x4
	bx lr

@ Decrements r0 by four until borrow. / 每次将 r0 减四，直至产生借位。
.global Arm9BusyWaitByLoop4
.type Arm9BusyWaitByLoop4,@function
Arm9BusyWaitByLoop4:
	subs r0,r0,#0x4
	bcs Arm9BusyWaitByLoop4
	bx lr
