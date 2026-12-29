.text
.arm
@ Pass the scanline IRQ to the Thumb dispatcher. / 转入 Thumb 函数处理扫描线中断。
.global ScanlineInterrupt
.type ScanlineInterrupt,@function
ScanlineInterrupt:
	stmdb sp!,{lr}
	bl EnterScanlineHandler
	ldmia sp!,{lr}
	bx lr

@ ===== function EnterScanlineHandler =====
EnterScanlineHandler:
	ldr r12,ScanlineHandlerAddress
	bx r12
ScanlineHandlerAddress:	.word DispatchScanlineAlarms
