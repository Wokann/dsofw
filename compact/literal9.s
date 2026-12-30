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
    sub sp, sp, #28
    ldr r4, [r0, #16]
    ldmia r0, {r5-r8}
    ldr r9, [r4, #1796]
    str r0, [sp, #16]
    add r2, r9, r2, lsl #4
    ldr r9, [r4, #1800]
    ldr r10, [r4, #1804]
    str r7, [sp, #20]
    str r8, [sp, #24]
    stmia sp, {r1, r2, r9, r10}
    @ Keep the sentinel after the predicted byte. / 预测字节后保留哨兵位。
    cmp r3, #256
    lsllo r3, r3, #24
    orrlo r3, r3, #0x800000
    movhs r3, #0
    mov r7, #1
.Lbit:
    ldmia sp, {r0, r1, r10, r11}
    cmp r3, #0
    @ Post-update the same counters through the addresses used by the loads.
    @ 取计数值的同时保留实际地址，当前位解出后原址更新。
    ldrb r9, [r10, r7, lsl #9]!
    addne r1, r1, #8
    moveq r2, r7
    addne r2, r7, #256
    addmi r2, r7, #512
    add r8, r0, r2, lsl #1
    ldrb r2, [r11, r2]!
    @ Keep the LZ probability in ip until the update, including across refills.
    @ 保留 ip 中的 LZ 概率直到更新完成，补输入字节时也不覆盖。
    ldrh ip, [r8]
    ldr r0, [r4, r9, lsl #2]
    ldr r2, [r4, r2, lsl #2]
    mov lr, ip, lsr #4
    add lr, r4, lr, lsl #1
    add lr, lr, #1536
    ldrsh lr, [lr, #2]
    ldmia r1, {r1, r9}
    @ Signed 16-bit coefficients, scores in the upper half of each counter.
    @ 三个系数为有符号半字，计数器的高半字保存得分。
    smulbb lr, r1, lr
    smlatt lr, r0, r1, lr
    smlatb lr, r2, r9, lr
    add r1, r4, #1280
    mov lr, lr, asr #14
    @ curve[128-x] = 65536 - curve[128+x]. / 从对称位置直接读互补概率。
    sub r1, r1, lr, lsl #1
    ldrh lr, [r1]
    cmp r5, #0x1000000
    blo .Lnormalize
.Lcut:
    mov lr, lr, lsl #16
    umull r1, r9, lr, r5
    ldr r1, [sp, #20]
    cmp r6, r9
    subhs r6, r6, r9
    subhs r5, r5, r9
    movlo r5, r9
    adc r7, r7, r7
    movhs r0, r0, lsr #8
    movhs r2, r2, lsr #8
    strb r0, [r10]
    strb r2, [r11]
    rsblo r0, ip, #2048
    addlo ip, ip, r0, lsr r1
    subhs ip, ip, ip, lsr r1
    strh ip, [r8]
    @ End prediction at the first mismatch. / 首次失配后改用普通树。
    teq r3, r7, lsl #31
    movmi r3, #0
    movpl r3, r3, lsl #1
    cmp r7, #256
    blo .Lbit
    ldr r1, [sp, #16]
    ldr r2, [sp, #24]
    and r0, r7, #255
    stmia r1, {r5, r6}
    str r2, [r1, #12]
    add sp, sp, #28
    pop {r4-r11, pc}
.Lnormalize:
    ldr r1, [sp, #24]
    mov r5, r5, lsl #8
    ldrb r9, [r1], #1
    str r1, [sp, #24]
    add r6, r9, r6, lsl #8
    b .Lcut
.size readLiteral, .-readLiteral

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
    mov r9, #0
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
