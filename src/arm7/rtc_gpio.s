.include "include/firmware.inc"

@ The delay counts apply to each edge, not to an entire byte.
@ 片选和时钟每次翻转都有各自的等待循环。
.equ RtcIoBase, 0x04000000
.equ RtcIoOffset, 0x138
.equ RtcData, 1
.equ RtcClock, 2
.equ RtcSelect, 4
.equ RtcOutputPins, 0x70
.equ RtcReadPins, 0x60
.equ RtcPinMask, 0x77
.equ RtcSelectDelay, 2
.equ RtcClockDelay, 9

.text
.arm

@ ===== function SelectRtcGpio =====
.global SelectRtcGpio
.type SelectRtcGpio,@function
SelectRtcGpio:
	mov r12,#RtcIoBase
	add r12,r12,#RtcIoOffset
	ldrh r0,[r12,#0x0]
	bic r0,r0,#RtcPinMask
	orr r0,r0,#(RtcOutputPins | RtcClock)
	strh r0,[r12,#0x0]
	mov r3,#RtcSelectDelay
SelectSetup:
	subs r3,r3,#0x1
	bne SelectSetup
	bic r0,r0,#RtcSelect
	orr r0,r0,#RtcSelect
	strh r0,[r12,#0x0]
	mov r3,#RtcSelectDelay
SelectHold:
	subs r3,r3,#0x1
	bne SelectHold
	bx lr

@ ===== function DeselectRtcGpio =====
.global DeselectRtcGpio
.type DeselectRtcGpio,@function
DeselectRtcGpio:
	mov r12,#RtcIoBase
	add r12,r12,#RtcIoOffset
	mov r3,#RtcSelectDelay
DeselectSetup:
	subs r3,r3,#0x1
	bne DeselectSetup
	ldrh r0,[r12,#0x0]
	bic r0,r0,#RtcSelect
	orr r0,r0,#0x0
	strh r0,[r12,#0x0]
	mov r3,#RtcSelectDelay
DeselectHold:
	subs r3,r3,#0x1
	bne DeselectHold
	bx lr

@ ===== function SendRtcGpioCommand =====
.global SendRtcGpioCommand
.type SendRtcGpioCommand,@function
SendRtcGpioCommand:
@ Send the register and direction together, low bit first. / 寄存器和方向合并为一字节，低位先发。
	mov r12,#RtcIoBase
	add r12,r12,#RtcIoOffset
	orr r1,r0,r1
	ldrh r0,[r12,#0x0]
	bic r0,r0,#RtcPinMask
	orr r0,r0,#(RtcOutputPins | RtcSelect)
	mov r2,#0x0
CommandBit:
	bic r0,r0,#(RtcData | RtcClock)
	orr r0,r0,#0x0
	mov r3,#0x1
	tst r3,r1, lsr r2
	movne r3,#0x1
	moveq r3,#0x0
	orr r0,r0,r3
	strh r0,[r12,#0x0]
	mov r3,#RtcClockDelay
CommandLow:
	subs r3,r3,#0x1
	bne CommandLow
	bic r0,r0,#RtcClock
	orr r0,r0,#RtcClock
	strh r0,[r12,#0x0]
	mov r3,#RtcClockDelay
CommandHigh:
	subs r3,r3,#0x1
	bne CommandHigh
	add r2,r2,#0x1
	cmp r2,#0x8
	bne CommandBit
	bx lr

@ ===== function SendRtcGpioBytes =====
.global SendRtcGpioBytes
.type SendRtcGpioBytes,@function
SendRtcGpioBytes:
	mov r12,#RtcIoBase
	add r12,r12,#RtcIoOffset
SendByte:
	stmdb sp!,{r0,r1}
	tst r0,#0x1
	ldreqh r1,[r0,#0x0]
	ldrneh r1,[r0,#-0x1]
	movne r1,r1, lsr #0x8
	ldrh r0,[r12,#0x0]
	bic r0,r0,#RtcPinMask
	orr r0,r0,#(RtcOutputPins | RtcSelect)
	mov r2,#0x0
SendBit:
	bic r0,r0,#(RtcData | RtcClock)
	orr r0,r0,#0x0
	mov r3,#0x1
	tst r3,r1, lsr r2
	movne r3,#0x1
	moveq r3,#0x0
	orr r0,r0,r3
	strh r0,[r12,#0x0]
	mov r3,#RtcClockDelay
SendLow:
	subs r3,r3,#0x1
	bne SendLow
	bic r0,r0,#RtcClock
	orr r0,r0,#RtcClock
	strh r0,[r12,#0x0]
	mov r3,#RtcClockDelay
SendHigh:
	subs r3,r3,#0x1
	bne SendHigh
	add r2,r2,#0x1
	cmp r2,#0x8
	bne SendBit
	ldmia sp!,{r0,r1}
	add r0,r0,#0x1
	subs r1,r1,#0x1
	bne SendByte
	bx lr

@ ===== function ReceiveRtcGpioBytes =====
.global ReceiveRtcGpioBytes
.type ReceiveRtcGpioBytes,@function
ReceiveRtcGpioBytes:
@ Preserve the other byte of each aligned halfword. / 按半字更新，保留相邻字节。
	mov r12,#RtcIoBase
	add r12,r12,#RtcIoOffset
ReceiveByte:
	stmdb sp!,{r0,r1}
	ldrh r0,[r12,#0x0]
	bic r0,r0,#RtcPinMask
	orr r0,r0,#(RtcReadPins | RtcSelect)
	mov r2,#0x0
	mov r1,#0x0
ReceiveBit:
	bic r0,r0,#(RtcData | RtcClock)
	orr r0,r0,#0x0
	strh r0,[r12,#0x0]
	mov r3,#RtcClockDelay
ReceiveLow:
	subs r3,r3,#0x1
	bne ReceiveLow
	ldrh r0,[r12,#0x0]
	and r3,r0,#RtcData
	cmp r3,#0x1
	moveq r3,#0x80
	movne r3,#0x0
	orr r2,r3,r2, lsr #0x1
	bic r0,r0,#RtcClock
	orr r0,r0,#RtcClock
	strh r0,[r12,#0x0]
	mov r3,#RtcClockDelay
ReceiveHigh:
	subs r3,r3,#0x1
	bne ReceiveHigh
	add r1,r1,#0x1
	cmp r1,#0x8
	bne ReceiveBit
	ldmia sp!,{r0,r1}
	tst r0,#0x1
	beq StoreLowByte
	ldrh r3,[r0,#-0x1]
	bic r3,r3,#0xff00
	mov r2,r2, lsl #0x8
	orr r3,r2,r3
	strh r3,[r0,#-0x1]
	b NextRtcByte
StoreLowByte:
	ldrh r3,[r0,#0x0]
	bic r3,r3,#0xff
	orr r3,r3,r2
	strh r3,[r0,#0x0]
NextRtcByte:
	add r0,r0,#0x1
	subs r1,r1,#0x1
	bne ReceiveByte
	bx lr
