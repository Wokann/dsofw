.text
.arm
@ Save the IRQ callback return address across the Thumb call. / 转入 Thumb 分派前保存中断回调返回地址。
.global Arm7AlarmInterrupt
.type Arm7AlarmInterrupt,@function
Arm7AlarmInterrupt:
	stmdb sp!,{lr}
	bl EnterAlarmHandler
	ldmia sp!,{lr}
	bx lr

@ ===== function EnterAlarmHandler =====
EnterAlarmHandler:
	ldr r12,AlarmHandlerAddress
	bx r12
AlarmHandlerAddress:	.word Arm7DispatchAlarm
