.text
@ ===== function WaitRtc =====
.arm
@ Poll the busy flag until the reply callback clears it. / 等待回复回调清除忙标志。
.global WaitRtc
.type WaitRtc,@function
WaitRtc:
	ldr r12,RtcRequestPtr
WaitRtcBusy:
	ldr r0,[r12,#0x0]
	cmp r0,#0x1
	beq WaitRtcBusy
	bx lr
RtcRequestPtr:	.word RtcRequest
