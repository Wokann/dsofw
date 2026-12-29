.include "include/firmware.inc"

.text

@ 此段随后覆盖复制至 ITCM；运行入口不是 CRT 初始内容。
@ This stub later replaces ITCM contents; its entry is not the CRT image.
.arm
.global TransitionLoadEntry
.type TransitionLoadEntry,@function
TransitionLoadEntry:
	ldr r0,Arm9StatePtr
	mov r1,#0x9
	str r1,[r0,#0x0]
	ldr r1,Arm7StatePtr
	b CheckArm7Transition
WaitForArm7Transition:
	mov r0,#0x400
	swi 0x30000
CheckArm7Transition:
	ldr r0,[r1,#0x0]
	cmp r0,#0xa
	bne WaitForArm7Transition
	ldr r1,ExmemcntPtr
	ldrh r0,[r1,#0x0]
	bic r0,r0,#0x4000
	strh r0,[r1,#0x0]
	mov r0,#0x0
	mcr p15,0x0,r0,c7,c0,0x4
	bx lr
Arm9StatePtr:	.word FirmwareBootSharedAddress + BootSharedArm9StateOffset
Arm7StatePtr:	.word FirmwareBootSharedAddress + BootSharedArm7StateOffset
ExmemcntPtr:	.word REG_EXMEMCNT_ARM9
