.include "include/firmware.inc"

.text
@ ===== function _ll_udiv =====
.arm
.global _ll_udiv
.type _ll_udiv,@function
_ll_udiv:
	stmdb sp!,{r4,r5,r6,r7,r11,r12,lr}
	mov r4,#0x0
	b CheckUnsignedDivisor

@ Bit 0 selects the remainder, bit 31 holds the result sign.
@ 位 0 选择余数，位 31 保存结果符号。
.global Arm9RemainderUnsigned64
.type Arm9RemainderUnsigned64,@function
Arm9RemainderUnsigned64:
	stmdb sp!,{r4,r5,r6,r7,r11,r12,lr}
	mov r4,#1
CheckUnsignedDivisor:
	orrs r5,r3,r2
	bne TryUnsignedWordDivision
	ldmia sp!,{r4,r5,r6,r7,r11,r12,lr}
	bx lr
TryUnsignedWordDivision:
	orrs r5,r1,r3
	bne DivideMagnitudes
	mov r1,r2
	bl DivideUnsignedNonzero
	cmp r4,#0x0
	movne r0,r1
	mov r1,#0x0
	ldmia sp!,{r4,r5,r6,r7,r11,r12,lr}
	bx lr

.global Arm9RemainderSigned64
.type Arm9RemainderSigned64,@function
Arm9RemainderSigned64:
	stmdb sp!,{r4,r5,r6,r7,r11,r12,lr}
	mov r4,r1
	orr r4,r4,#1
	b Arm9SignedDivMod

.global Arm9DivideSigned64
.type Arm9DivideSigned64,@function
Arm9DivideSigned64:
	stmdb sp!,{r4,r5,r6,r7,r11,r12,lr}
	eor r4,r1,r3
	mov r4,r4, asr #0x1
	mov r4,r4, lsl #0x1
Arm9SignedDivMod:
	orrs r5,r3,r2
	bne TrySignedWordDivision
	ldmia sp!,{r4,r5,r6,r7,r11,r12,lr}
	bx lr
TrySignedWordDivision:
@ Use signed 32-bit division when both inputs fit, then sign-extend.
@ 两个操作数均能用有符号 32 位表示时，走短除法路径并符号扩展。
	mov r5,r0, lsr #0x1f
	add r5,r5,r1
	mov r6,r2, lsr #0x1f
	add r6,r6,r3
	orrs r6,r5,r6
	bne MagnitudeOfDividend
	mov r1,r2
	bl _s32_div_f
	ands r4,r4,#0x1
	movne r0,r1
	mov r1,r0, asr #0x1f
	ldmia sp!,{r4,r5,r6,r7,r11,r12,lr}
	bx lr
MagnitudeOfDividend:
	cmp r1,#0x0
	bge MagnitudeOfDivisor
	rsbs r0,r0,#0x0
	rsc r1,r1,#0x0
MagnitudeOfDivisor:
	cmp r3,#0x0
	bge DivideMagnitudes
	rsbs r2,r2,#0x0
	rsc r3,r3,#0x0
DivideMagnitudes:
	orrs r5,r1,r0
	beq ZeroDivisionResult
	mov r5,#0x0
	mov r6,#0x1
	cmp r3,#0x0
	bmi CheckDividendTopBit
NormalizeDivisor:
	add r5,r5,#0x1
	adds r2,r2,r2
	adcs r3,r3,r3
	bpl NormalizeDivisor
	add r6,r6,r5
CheckDividendTopBit:
	cmp r1,#0x0
	blt BeginLongDivision
NormalizeDividend:
	cmp r6,#0x1
	beq BeginLongDivision
	sub r6,r6,#0x1
	adds r0,r0,r0
	adcs r1,r1,r1
	bpl NormalizeDividend
@ r11:r12 accumulates the quotient, r7:r1:r0 tracks the signed remainder.
@ r11:r12 逐位生成商，r7:r1:r0 保存带符号的部分余数。
BeginLongDivision:
	mov r7,#0x0
	mov r12,#0x0
	mov r11,#0x0
	b SubtractDivisor
AppendQuotientOne:
	orr r12,r12,#0x1
	subs r6,r6,#0x1
	beq SelectDivisionResult
	adds r0,r0,r0
	adcs r1,r1,r1
	adcs r7,r7,r7
SubtractDivisor:
	subs r0,r0,r2
	sbcs r1,r1,r3
	sbcs r7,r7,#0x0
	adds r12,r12,r12
	adc r11,r11,r11
	cmp r7,#0x0
	bge AppendQuotientOne
@ For a negative remainder the next step adds the divisor back.
@ 部分余数为负时，下一轮改为加回除数。
NegativePartialRemainder:
	subs r6,r6,#0x1
	beq RestoreRemainder
	adds r0,r0,r0
	adcs r1,r1,r1
	adc r7,r7,r7
	adds r0,r0,r2
	adcs r1,r1,r3
	adc r7,r7,#0x0
	adds r12,r12,r12
	adc r11,r11,r11
	cmp r7,#0x0
	bge AppendQuotientOne
	b NegativePartialRemainder
RestoreRemainder:
	adds r0,r0,r2
	adc r1,r1,r3
SelectDivisionResult:
	ands r7,r4,#0x1
	moveq r0,r12
	moveq r1,r11
	beq ApplyResultSign
	subs r7,r5,#0x20
	movge r0,r1, lsr r7
	bge ClearDivisionHighWord
	rsb r7,r5,#0x20
	mov r0,r0, lsr r5
	orr r0,r0,r1, lsl r7
	mov r1,r1, lsr r5
	b ApplyResultSign
@ Both shift paths skip this copy of the high-word shift. / 两条移位路径都跳过这组重复的高字移位指令。
	mov r0,r1, lsr r7
	mov r1,#0x0
ApplyResultSign:
	cmp r4,#0x0
	blt NegateDivisionResult
	ldmia sp!,{r4,r5,r6,r7,r11,r12,lr}
	bx lr
NegateDivisionResult:
	rsbs r0,r0,#0x0
	rsc r1,r1,#0x0
	ldmia sp!,{r4,r5,r6,r7,r11,r12,lr}
	bx lr
ZeroDivisionResult:
	mov r0,#0x0
ClearDivisionHighWord:
	mov r1,#0x0
	cmp r4,#0x0
	blt NegateDivisionResult
	ldmia sp!,{r4,r5,r6,r7,r11,r12,lr}
	bx lr

@ Multiply modulo 2^64. Both signed and unsigned operands use this entry.
@ 仅保留乘积的低 64 位，有符号和无符号乘法共用此入口。
.global _ll_mul
.type _ll_mul,@function
_ll_mul:
	stmdb sp!,{r4,r5,lr}
	umull r5,r4,r0,r2
	mla r4,r0,r3,r4
	mla r4,r2,r1,r4
	mov r1,r4
	mov r0,r5
	ldmia sp!,{r4,r5,lr}
	bx lr

@ 32-bit signed division with remainder: r0 = quotient, r1 = remainder. / 32 位有符号除法及取余：r0 为商，r1 为余数。
.global _s32_div_f
.type _s32_div_f,@function
_s32_div_f:
	eor r12,r0,r1
	and r12,r12,#0x80000000
	cmp r0,#0x0
	rsblt r0,r0,#0x0
	addlt r12,r12,#0x1
	cmp r1,#0x0
	rsblt r1,r1,#0x0
	beq ApplyWordSigns
	cmp r0,r1
	movcc r1,r0
	movcc r0,#0x0
	bcc ApplyWordSigns
	mov r2,#0x1c
	mov r3,r0, lsr #0x4
	cmp r1,r3, lsr #0xc
	suble r2,r2,#0x10
	movle r3,r3, lsr #0x10
	cmp r1,r3, lsr #0x4
	suble r2,r2,#0x8
	movle r3,r3, lsr #0x8
	cmp r1,r3
	suble r2,r2,#0x4
	movle r3,r3, lsr #0x4
	mov r0,r0, lsl r2
	rsb r1,r1,#0x0
	adds r0,r0,r0
	add r2,r2,r2, lsl #0x1
@ 按已跳过的位数进入除法展开步骤；每步 3 条 ARM 指令。
@ Enter the unrolled division at the skipped-bit index; 3 ARM instructions per step.
SignedDivisionPC:
	add pc,pc,r2, lsl #0x2
	nop
SignedDivisionSteps:
.rept 32
	adcs r3,r1,r3, lsl #0x1
	subcc r3,r3,r1
	adcs r0,r0,r0
.endr
SignedDivisionEnd:
.if (SignedDivisionSteps - SignedDivisionPC != 8) || (SignedDivisionEnd - SignedDivisionSteps != 32 * 12)
    .error "ARM division dispatch layout changed"
.endif
	mov r1,r3
ApplyWordSigns:
	ands r3,r12,#0x80000000
	rsbne r0,r0,#0x0
	ands r3,r12,#0x1
	rsbne r1,r1,#0x0
	bx lr

@ 32-bit unsigned division with remainder; the first entry returns immediately for a zero divisor. / 32 位无符号除法及取余；除数为零时第一个入口直接返回。
.global _u32_div_f
.type _u32_div_f,@function
_u32_div_f:
	cmp r1,#0x0
	bxeq lr

@ The 64-bit fast path already checked the divisor.
@ 64 位除法的快速路径已排除零除数。
DivideUnsignedNonzero:
	cmp r0,r1
	movcc r1,r0
	movcc r0,#0x0
	bxcc lr
	mov r2,#0x1c
	mov r3,r0, lsr #0x4
	cmp r1,r3, lsr #0xc
	suble r2,r2,#0x10
	movle r3,r3, lsr #0x10
	cmp r1,r3, lsr #0x4
	suble r2,r2,#0x8
	movle r3,r3, lsr #0x8
	cmp r1,r3
	suble r2,r2,#0x4
	movle r3,r3, lsr #0x4
	mov r0,r0, lsl r2
	rsb r1,r1,#0x0
	adds r0,r0,r0
	add r2,r2,r2, lsl #0x1
@ 按已跳过的位数进入除法展开步骤；每步 3 条 ARM 指令。
@ Enter the unrolled division at the skipped-bit index; 3 ARM instructions per step.
UnsignedDivisionPC:
	add pc,pc,r2, lsl #0x2
	nop
UnsignedDivisionSteps:
.rept 32
	adcs r3,r1,r3, lsl #0x1
	subcc r3,r3,r1
	adcs r0,r0,r0
.endr
UnsignedDivisionEnd:
.if (UnsignedDivisionSteps - UnsignedDivisionPC != 8) || (UnsignedDivisionEnd - UnsignedDivisionSteps != 32 * 12)
    .error "ARM division dispatch layout changed"
.endif
	mov r1,r3
	bx lr

@ ===== function Arm9InitRuntimeState =====
.global Arm9InitRuntimeState
.type Arm9InitRuntimeState,@function
Arm9InitRuntimeState:
	stmdb sp!,{lr}
	blx GetRuntimeWord
	mov r1,#0x0
	str r1,[r0,#0x0]
	blx GetRuntimeState
	mov r1,#0x0
	str r1,[r0,#0x4]
	str r1,[r0,#0x8]
	str r1,[r0,#0xc]
	str r1,[r0,#0x10]
	str r1,[r0,#0x14]
	ldmia sp!,{lr}
	bx lr

@ Clear masked bits, XOR in the changes and return the previous word.
@ 先清除掩码选中的位，再异或更新，返回原值。
.global Arm9UpdateRuntimeWord
.type Arm9UpdateRuntimeWord,@function
Arm9UpdateRuntimeWord:
	stmdb sp!,{r0,r1,r2,r12,lr}
	blx GetRuntimeWord
	mov r3,r0
	ldmia sp!,{r0,r1,r2,r12,lr}
	ldr r2,[r3]
	bic r12,r2,r0
	eor r12,r12,r1
	str r12,[r3]
	mov r0,r2
	bx lr

@ Map bits 16–20 to 8–12 in storage. The returned flags include bit 30.
@ 存储时把位 16–20 移到位 8–12，返回时还原位置并置位 30。
.global Arm9UpdateRuntimeFlags
.type Arm9UpdateRuntimeFlags,@function
Arm9UpdateRuntimeFlags:
	and r2,r0,#0x1f
	and r3,r0,#0x1f0000
	orr r0,r2,r3, lsr #8
	and r2,r1,#0x1f
	and r3,r1,#0x1f0000
	orr r1,r2,r3, lsr #8
	stmdb sp!,{r0,r1,r2,r12,lr}
	blx GetRuntimeWord
	mov r3,r0
	ldmia sp!,{r0,r1,r2,r12,lr}
	ldr r2,[r3]
	bic r12,r2,r0
	eor r12,r12,r1
	str r12,[r3]
	and r0,r2,#0x1f
	and r2,r2,#0x1f00
	orr r0,r0,r2, lsl #8
	orr r0,r0,#0x40000000
	bx lr
