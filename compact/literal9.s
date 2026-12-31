.syntax unified
.arm
.text
.global readLiteral
.type readLiteral, %function
@ r3 = match prefix, r4 = mixer, r5:r6 = range/code, r7 = tree node.
@ r8 = current LZ probability address, r10/r11 = counter addresses.
@ r3 为匹配前缀，r4 为模型，r5:r6 为区间和编码，r7 为树节点。
@ r8 指向 LZ 概率，r10 和 r11 分别指向上下文和节点计数器。
readLiteral:
    push {r4-r11, lr}
    sub sp, sp, #36
    ldr r4, [r0, #16]
    ldmia r0, {r5-r7, lr}
    add r10, r4, #1792
    ldmib r10, {r7, r10, r11}
    add ip, r7, r2, lsl #4
    @ Load plain coefficients once for this byte. ip then points at matched weights.
    @ 每字节只取一次普通树系数，ip 随后指向匹配树的系数。
    ldmia ip!, {r2, r9}
    stmia sp, {r0-r2, r9-r11, ip, lr}

    @ Predicted bits can fall through to the plain tree only once per byte.
    @ 每个字节只会从预测树切入普通树一次，普通树不再检查预测状态。
    .macro literalStep matched
    .if \matched
    ldmib sp, {r0-r2, r10, r11, lr}
    cmp r3, #0
    .else
    ldmib sp, {r0, r1}
    .endif
    ldrb ip, [r10, r7, lsl #9]
    .if \matched
    ldmia lr, {r1, r9}
    addpl r2, r7, #256
    addmi r2, r7, #512
    add r8, r0, r2, lsl #1
    ldrb r2, [r11, r2]!
    .else
    add r8, r0, r7, lsl #1
    ldrb r2, [r11, r7]
    .endif
    @ Keep the LZ probability in ip until the update, including across refills.
    @ 保留 ip 中的 LZ 概率直到更新完成，补输入字节时也不覆盖。
    ldr r0, [r4, ip, lsl #2]
    ldrh ip, [r8]
    ldr r2, [r4, r2, lsl #2]
    mov lr, ip, lsr #4
    .if \matched
    add lr, r4, lr, lsl #1
    add lr, lr, #1536
    ldrsh lr, [lr, #2]
    .else
    add lr, r3, lr, lsl #1
    ldrsh lr, [lr, #242]
    .endif
    @ SMLATT uses the high half of r9. LSR below uses only its low byte.
    @ SMLATT 取 r9 高半字的节点系数，后面的 LSR 只取低字节的更新位移。
    @ Schedule the refill test between the signed load and the multiply.
    @ 把补读判断放在半字读取和乘法之间，以下乘加保留条件标志。
    cmp r5, #0x1000000
    smulbb lr, r1, lr
    smlatt lr, r0, r1, lr
    smlatt lr, r2, r9, lr
    .if \matched
    add r1, r4, #1280
    .endif
    mov lr, lr, asr #14
    @ curve[128-x] = 65536 - curve[128+x]. / 从对称位置直接读互补概率。
    .if \matched
    sub r1, r1, lr, lsl #1
    ldrh lr, [r1]
    .else
    sub r1, r3, lr, lsl #1
    ldrh lr, [r1, #-16]
    .endif
    .if \matched
    blo .LnormalizeMatch
.LcutMatch:
    .else
    blo .LnormalizePlain
.LcutPlain:
    .endif
    mov lr, lr, lsl #16
    umull r1, lr, r5, lr
    cmp r6, lr
    subhs r6, r6, lr
    subhs r5, r5, lr
    movlo r5, lr
    movhs r0, r0, lsr #8
    movhs r2, r2, lsr #8
    strb r0, [r10, r7, lsl #9]
    .if \matched
    strb r2, [r11]
    .else
    strb r2, [r11, r7]
    .endif
    adc r7, r7, r7
    rsblo r0, ip, #2048
    addlo ip, ip, r0, lsr r9
    subhs ip, ip, ip, lsr r9
    strh ip, [r8]
    .endm

    mov r7, #1
    cmp r3, #256
    bhs .Lplain
    lsl r3, r3, #24
.LmatchedBit:
    literalStep 1
    cmp r7, #256
    bhs .Ldone
    teq r3, r7, lsl #31
    movpl r3, r3, lsl #1
    bpl .LmatchedBit
    @ On mismatch restore the plain weights and bases once, then keep them
    @ for all remaining bits. Plain-only bytes already hold these registers.
    @ 预测失配时只恢复一次系数与计数器基址，普通字节直接沿用入口寄存器。
    add r0, sp, #12
    ldmia r0, {r9-r11}
.Lplain:
    @ A 1296-byte bias is encodable in one ADD. Both tables fit the load offsets.
    @ 用单条 ADD 偏移 1296 字节，曲线中点和基础分值表均可直接取半字。
    add r3, r4, #1296
.LplainBit:
    literalStep 0
    cmp r7, #256
    blo .LplainBit
.Ldone:
    ldr r1, [sp]
    ldr r2, [sp, #28]
    and r0, r7, #255
    stmia r1, {r5, r6}
    str r2, [r1, #12]
    add sp, sp, #36
    pop {r4-r11, pc}

.macro refill target
    @ Keep the coefficient and shift in r9 across refills.
    @ 只用 r1 补充输入，不覆盖 r9 中的更新位移。
    ldr r1, [sp, #28]
    add r1, r1, #1
    str r1, [sp, #28]
    ldrb r1, [r1, #-1]
    mov r5, r5, lsl #8
    add r6, r1, r6, lsl #8
    b \target
.endm
.LnormalizeMatch:
    refill .LcutMatch
.LnormalizePlain:
    refill .LcutPlain
.size readLiteral, .-readLiteral

@ Decode a single flag. The refill and both outcomes use conditional execution.
@ 单个位标记的补读和区间更新均用条件指令，避免数据相关跳转。
.global rareBit
.type rareBit, %function
rareBit:
    push {r4-r6, lr}
    ldmia r0, {r2-r5}
    ldrh r6, [r1]
    cmp r2, #0x1000000
    ldrblo ip, [r5], #1
    movlo r2, r2, lsl #8
    orrlo r3, ip, r3, lsl #8
    strlo r5, [r0, #12]
    mov ip, r6, lsl #21
    umull lr, r5, ip, r2
    cmp r3, r5
    rsblo ip, r6, #2048
    movlo r2, r5
    addlo r6, r6, ip, lsr r4
    subhs r2, r2, r5
    subhs r3, r3, r5
    subhs r6, r6, r6, lsr r4
    stmia r0, {r2, r3}
    strh r6, [r1]
    movlo r0, #0
    movhs r0, #1
    pop {r4-r6, pc}
.size rareBit, .-rareBit

.global tree
.type tree, %function
@ Keep range, code, rate and the input pointer in r4-r7 across the
@ 1..8 bits of a tree. ADC and RRX consume the same bit in opposite orders.
@ 解一棵树时把区间状态保留在寄存器里，同一进位分别按正序和逆序累积。
tree:
    push {r0, r3-r11, lr}
    ldmia r0, {r4-r7}
    mov r3, r2
    mov r8, #1
    @ RRX replaces the high n bits. The final shift discards all older bits.
    @ RRX 写入最高的 n 位，返回前的右移会丢弃其余旧位。
.Ltree:
    add r10, r1, r8, lsl #1
    cmp r4, #0x1000000
    ldrh r11, [r10]
    blo .Lfill
.Lsplit:
    @ Probabilities are 11-bit fractions. / 概率按 11 位小数表示。
    mov r0, r11, lsl #21
    umull lr, ip, r0, r4
    cmp r5, ip
    adc r8, r8, r8
    rrx r9, r9
    rsblo r0, r11, #2048
    movlo r4, ip
    addlo r11, r11, r0, lsr r6
    subhs r4, r4, ip
    subhs r5, r5, ip
    subhs r11, r11, r11, lsr r6
    subs r2, r2, #1
    strh r11, [r10]
    bne .Ltree
    pop {r0, r1}
    stmia r0, {r4-r7}
    cmp r1, #0
    mov r2, #1
    subeq r0, r8, r2, lsl r3
    rsbne r3, r3, #32
    movne r0, r9, lsr r3
    pop {r4-r11, pc}
.Lfill:
    ldrb ip, [r7], #1
    mov r4, r4, lsl #8
    orr r5, ip, r5, lsl #8
    b .Lsplit
.size tree, .-tree
