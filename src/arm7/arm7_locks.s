.include "include/firmware.inc"

.text
.thumb
@ ===== function Arm7ReleaseCard =====
@ Tail-call the unlock routine with the lock ID in r0. / 保留 r0 中的锁编号，尾调用解锁函数。
.global Arm7ReleaseCard
.type Arm7ReleaseCard,@function
Arm7ReleaseCard:
	ldr r1,UnlockCardAddress
	bx r1
UnlockCardAddress:	.word Arm7UnlockCard
.arm

@ ===== function Arm7AllocateLockId =====
@ Test the high bit first in each word. The second word starts at ID 0xA0.
@ 每个字从最高位开始查找，第二个字的锁编号从 0xA0 开始。
.global Arm7AllocateLockId
.type Arm7AllocateLockId,@function
Arm7AllocateLockId:
	ldr r3,Arm7LockBitmap
	ldr r1,[r3,#0x0]
	mov r2,#0x0
	mov r0,#0x80000000
ScanFirstLockWord:
	tst r1,r0
	bne CheckFirstLockWord
	add r2,r2,#0x1
	cmp r2,#0x20
	beq CheckFirstLockWord
	mov r0,r0, lsr #0x1
	b ScanFirstLockWord
CheckFirstLockWord:
	cmp r2,#0x20
	movne r0,#0x80
	bne ClaimLockBit
	add r3,r3,#0x4
	ldr r1,[r3,#0x0]
	mov r2,#0x0
	mov r0,#0x80000000
ScanSecondLockWord:
	tst r1,r0
	bne CheckSecondLockWord
	add r2,r2,#0x1
	cmp r2,#0x20
	beq CheckSecondLockWord
	mov r0,r0, lsr #0x1
	b ScanSecondLockWord
CheckSecondLockWord:
	cmp r2,#0x20
	ldr r0,NoLockIdAvailable
	bxeq lr
	mov r0,#0xa0
ClaimLockBit:
	add r0,r0,r2
	mov r1,#0x80000000
	mov r1,r1, lsr r2
	ldr r2,[r3,#0x0]
	bic r2,r2,r1
	str r2,[r3,#0x0]
	bx lr
Arm7LockBitmap:	.word FirmwareSystemWorkAddress + SystemWorkArm7LockIdsOffset
NoLockIdAvailable:	.word 0xFFFFFFFD
