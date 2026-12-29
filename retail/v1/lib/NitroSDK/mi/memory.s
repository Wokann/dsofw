.macro DefineMemoryTransfers fill16, copy16, fill32, copy32, fast
@ Fill takes value, destination and byte count. / 填充参数依次为值、目标和字节数。
.global \fill16
.type \fill16,@function
\fill16:
	mov r3,#0x0
FillHalfwords:
	cmp r3,r2
	strlth r0,[r1,r3]
	addlt r3,r3,#0x2
	blt FillHalfwords
	bx lr

@ Copy takes source, destination and byte count. / 复制参数依次为源、目标和字节数。
.global \copy16
.type \copy16,@function
\copy16:
	mov r12,#0x0
CopyHalfwords:
	cmp r12,r2
	ldrlth r3,[r0,r12]
	strlth r3,[r1,r12]
	addlt r12,r12,#0x2
	blt CopyHalfwords
	bx lr

.global \fill32
.type \fill32,@function
\fill32:
	add r12,r1,r2
FillWords:
	cmp r1,r12
	stmltia r1!,{r0}
	blt FillWords
	bx lr

.global \copy32
.type \copy32,@function
\copy32:
	add r12,r1,r2
CopyWords:
	cmp r1,r12
	ldmltia r0!,{r2}
	stmltia r1!,{r2}
	blt CopyWords
	bx lr

@ Fill 32 bytes per iteration, then the remaining words. / 每轮写 32 字节，余下部分逐字写入。
.global \fast
.type \fast,@function
\fast:
	stmdb sp!,{r4,r5,r6,r7,r8,r9}
	add r9,r1,r2
	mov r12,r2, lsr #0x5
	add r12,r1,r12, lsl #0x5
	mov r2,r0
	mov r3,r2
	mov r4,r2
	mov r5,r2
	mov r6,r2
	mov r7,r2
	mov r8,r2
FillBlocks:
	cmp r1,r12
	stmltia r1!,{r0,r2,r3,r4,r5,r6,r7,r8}
	blt FillBlocks
FillTail:
	cmp r1,r9
	stmltia r1!,{r0}
	blt FillTail
	ldmia sp!,{r4,r5,r6,r7,r8,r9}
	bx lr
.endm

.macro DefineByteTransfers fill, copy, swap
@ Byte fill takes the destination first. / 逐字节填充的首参数是目标地址。
.global \fill
.type \fill,@function
\fill:
	mov r12,#0x0
FillByteLoop:
	cmp r12,r2
	strltb r1,[r0,r12]
	addlt r12,r12,#0x1
	blt FillByteLoop
	bx lr

.global \copy
.type \copy,@function
\copy:
	mov r12,#0x0
CopyByteLoop:
	cmp r12,r2
	ldrltb r3,[r0,r12]
	strltb r3,[r1,r12]
	addlt r12,r12,#0x1
	blt CopyByteLoop
	bx lr

@ Return the previous value at r1. / 将 r0 写入 r1 指向的地址并返回旧值。
.global \swap
.type \swap,@function
\swap:
	swp r0,r0,[r1]
	bx lr
.endm

.text
.arm

#ifdef ARM7
DefineMemoryTransfers Arm7_MIi_CpuClear16, Arm7_MIi_CpuCopy16,\
                      Arm7_MIi_CpuClear32, Arm7_MIi_CpuCopy32, Arm7_MIi_CpuClearFast

DefineByteTransfers Arm7_MI_CpuFill8, Arm7_MI_CpuCopy8, Arm7_MI_SwapWord
#else
DefineMemoryTransfers MIi_CpuClear16, MIi_CpuCopy16,\
                      MIi_CpuClear32, MIi_CpuCopy32, MIi_CpuClearFast

@ Copy 32 bytes at a time, then whole words. / 每轮复制 32 字节，再逐字复制尾部。
.global MIi_CpuCopyFast
.type MIi_CpuCopyFast,@function
MIi_CpuCopyFast:
	stmdb sp!,{r4,r5,r6,r7,r8,r9,r10}
	add r10,r1,r2
	mov r12,r2, lsr #0x5
	add r12,r1,r12, lsl #0x5
CopyBlocks:
	cmp r1,r12
	ldmltia r0!,{r2,r3,r4,r5,r6,r7,r8,r9}
	stmltia r1!,{r2,r3,r4,r5,r6,r7,r8,r9}
	blt CopyBlocks
CopyTail:
	cmp r1,r10
	ldmltia r0!,{r2}
	stmltia r1!,{r2}
	blt CopyTail
	ldmia sp!,{r4,r5,r6,r7,r8,r9,r10}
	bx lr

DefineByteTransfers MI_CpuFill8, MI_CpuCopy8, MI_SwapWord
#endif
