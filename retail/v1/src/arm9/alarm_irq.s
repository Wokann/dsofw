.include "include/firmware.inc"

.text
.arm
@ BLX enters the Thumb alarm dispatcher. / 用 BLX 进入 Thumb 闹钟分派函数。
.global AlarmIrqEntry
.type AlarmIrqEntry,@function
AlarmIrqEntry:
	stmdb sp!,{lr}
	blx DispatchAlarm
	ldmia sp!,{lr}
	bx lr
