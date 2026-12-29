.include "include/firmware.inc"

.text
.thumb

@ ===== function ReleaseCartridge =====
@ Both tail calls preserve the lock ID in r0. / 两处尾调用均保留 r0 中的锁编号。
.global ReleaseCartridge
.type ReleaseCartridge,@function
ReleaseCartridge:
	ldr r1,UnlockCartridgeAddress
	bx r1
UnlockCartridgeAddress:	.word UnlockCartridge

@ ===== function ReleaseCard =====
.global ReleaseCard
.type ReleaseCard,@function
ReleaseCard:
	ldr r1,UnlockCardAddress
	bx r1
UnlockCardAddress:	.word UnlockCard

@ ===== function AllocateLockId =====
.arm
.global AllocateLockId
.type AllocateLockId,@function
AllocateLockId:
@ CLZ gives the index of the first free bit. A count of 32 means none.
@ CLZ 得到首个空闲位的序号，结果为 32 表示当前字无可用位。
	ldr r3,AllocateBitmap
	ldr r1,[r3,#0x0]
	clz r2,r1
	cmp r2,#0x20
	movne r0,#0x40
	bne ClaimLockBit
	add r3,r3,#0x4
	ldr r1,[r3,#0x0]
	clz r2,r1
	cmp r2,#0x20
	ldr r0,NoLockIdAvailable
	bxeq lr
	mov r0,#0x60
ClaimLockBit:
	add r0,r0,r2
	mov r1,#0x80000000
	mov r1,r1, lsr r2
	ldr r2,[r3,#0x0]
	bic r2,r2,r1
	str r2,[r3,#0x0]
	bx lr
AllocateBitmap:	.word FirmwareSystemWorkAddress + SystemWorkArm9LockIdsOffset
NoLockIdAvailable:	.word 0xFFFFFFFD

@ ===== function FreeLockId =====
.global FreeLockId
.type FreeLockId,@function
FreeLockId:
@ IDs 0x40 and 0x60 select the top bits of the two words.
@ 锁编号 0x40 和 0x60 分别对应两个字的最高位。
	ldr r3,ReleaseBitmap
	cmp r0,#0x60
	addpl r3,r3,#0x4
	subpl r0,r0,#0x60
	submi r0,r0,#0x40
	mov r1,#0x80000000
	mov r1,r1, lsr r0
	ldr r2,[r3,#0x0]
	orr r2,r2,r1
	str r2,[r3,#0x0]
	bx lr
ReleaseBitmap:	.word FirmwareSystemWorkAddress + SystemWorkArm9LockIdsOffset
