.include "include/firmware.inc"

.text
.thumb

.global InitializeBootProcedureCallbacks
.type InitializeBootProcedureCallbacks,@function
InitializeBootProcedureCallbacks:
@ Fetch BIOS boot procedures, derive and store firmware callback pointers.
@ 取得 BIOS 启动过程，推导并保存固件回调指针。
	swi 0x1d
	mov r8,r8
	ldr r2,BootProcedureMaskPtr
	ldr r2,[r2,#0x0]
	eor r1,r2
	ldr r2,CardIrqHandlerPtr
	str r1,[r2,#0x0]
	eor r1,r0
	ldr r2,StartCardPtr
	str r1,[r2,#0x0]
	eor r1,r3
	ldr r2,EnterAgbModePtr
	str r1,[r2,#0x0]
	bx lr
BootProcedureMaskPtr:	.word BootProcedureMask
CardIrqHandlerPtr:	.word CardIrqHandler
StartCardPtr:	.word StartCard
EnterAgbModePtr:	.word EnterAgbMode
