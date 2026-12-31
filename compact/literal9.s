.syntax unified
.arm
.text
@ Private convention for readTokens and its helpers. / 解码循环的内部约定。
@ r4 = rate, r5:r6 = range:code, r7 = input, r8 = output,
@ r9 = model, r10 = state, r11 = most recent distance.
@ r4 更新位移，r5:r6 区间，r7 输入，r8 输出，r9 模型，r10 状态，r11 最近距离。
.type readLiteral, %function
readLiteral:
    @ r0 is the output base. Both streams are word aligned.
    @ r0 指向输出起点。两条流都按字对齐。
    push {r4, r8-r11, lr}
    sub sp, sp, #32
    cmp r10, #7
    ldrbhs r3, [r8, -r11]
    movlo r3, #256
    and r2, r8, #1
    sub r0, r8, r0
    cmp r4, #5
    ldr r4, =14440
    add r4, r4, r9
    sub r1, r4, #12288
    mov ip, #0
    bne .Lresource
    cmp r0, #2
    ldrbhs ip, [r8, #-2]
    cmp r0, #1
    ldrbhs r0, [r8, #-1]
    mov r0, r0, lsr #6
    orr r0, r0, r2, lsl #2
    add r0, r0, r0, lsl #1
    add r1, r1, r0, lsl #9
    b .Lcontext
.Lresource:
    cmp r0, #1
    ldrbhs ip, [r8, #-1]
    mov ip, ip, lsr #2
.Lcontext:
    add r10, r4, #3344
    add r10, r10, ip, lsl #1
    add r10, r10, r2
    add r11, r4, #1808
    add r11, r11, r2, lsl #8
    add r11, r11, r2, lsl #9
    ldr ip, [r4, #1796]
    mov lr, r7
    add ip, ip, r2, lsl #4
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
    and r0, r7, #255
    ldr r7, [sp, #28]
    add sp, sp, #32
    pop {r4, r8-r11, pc}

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

@ Decode one flag into carry. r1 and r3 survive the call.
@ 用进位返回一位，保留 r1 和 r3。
.type rareBit, %function
rareBit:
    cmp r5, #0x1000000
    ldrh r0, [r1]
    blo .LrefillFlag
.Lflag:
    mov r2, r0, lsl #21
    umull ip, r2, r5, r2
    cmp r6, r2
    rsblo ip, r0, #2048
    movlo r5, r2
    addlo r0, r0, ip, lsr r4
    subhs r5, r5, r2
    subhs r6, r6, r2
    subhs r0, r0, r0, lsr r4
    strh r0, [r1]
    bx lr
.LrefillFlag:
    ldrb ip, [r7], #1
    mov r5, r5, lsl #8
    orr r6, ip, r6, lsl #8
    b .Lflag
.size rareBit, .-rareBit

@ r1 = tree base, r2 = bits. Return forward and reversed indices in
@ r0 and r2, respectively. r3 holds the caller's base value.
@ 同时返回正序和反序树索引，保留 r3 的基值。
.type tree, %function
tree:
    push {r3, r8-r11, lr}
    mov r8, #1
    mov r9, r2
.Ltree:
    add r10, r1, r8, lsl #1
    cmp r5, #0x1000000
    ldrh r11, [r10]
    blo .Lfill
.Lsplit:
    mov r0, r11, lsl #21
    umull lr, ip, r0, r5
    cmp r6, ip
    adc r8, r8, r8
    @ Accumulate the reverse bits without changing carry.
    @ 反序累积不改变进位。
    rrx r3, r3
    rsblo r0, r11, #2048
    movlo r5, ip
    addlo r11, r11, r0, lsr r4
    subhs r5, r5, ip
    subhs r6, r6, ip
    subhs r11, r11, r11, lsr r4
    subs r2, r2, #1
    strh r11, [r10]
    bne .Ltree
    mov r0, #1
    sub r0, r8, r0, lsl r9
    rsb r9, r9, #32
    mov r2, r3, lsr r9
    pop {r3, r8-r11, pc}
.Lfill:
    ldrb ip, [r7], #1
    mov r5, r5, lsl #8
    orr r6, ip, r6, lsl #8
    b .Lsplit
.size tree, .-tree
@ r1 = length model, r8 bit 0 = byte lane. / r1 长度模型，r8 最低位为通道。
.Llength:
    push {lr}
    bl rareBit
    movlo r3, #2
    addlo r1, r1, #4
    blo 1f
    add r1, r1, #2
    bl rareBit
    movlo r3, #10
    addlo r1, r1, #34
    movhs r3, #18
    addhs r1, r1, #66
    movhs r2, #8
    bhs 2f
1:
    tst r8, #1
    addne r1, r1, #16
    mov r2, #3
2:
    bl tree
    add r3, r0, r3
    pop {pc}

@ Stack slots 0..8 hold the older distances, 12..24 the four arguments.
@ 28 is the next draw or stop position, 32 the verified input boundary.
@ 栈内依次保存三个历史距离、四个参数、下一绘制或停止位置、校验边界。
.global readTokens
.type readTokens, %function
readTokens:
    push {r4-r11, lr}
    sub sp, sp, #36
    add ip, sp, #12
    stmia ip, {r0-r3}
    ldr ip, [sp, #72]
    str ip, [sp, #32]
    ldr r1, [sp, #76]
    cmp r1, #0
    movne r3, #0
    str r3, [sp, #28]
    ldmia r2, {r5, r6}
    ldr r4, [r2, #8]
    ldr r7, [r2, #12]
    ldr r9, [r2, #16]
    ldr ip, =14440
    sub r9, r9, ip
    ldr r8, [r2, #20]
    ldr r10, [r2, #24]
    ldr r11, [r2, #28]
    add ip, r2, #32
    ldmia ip, {r0-r2}
    stmia sp, {r0-r2}
.Lnext:
    ldr r0, [sp, #28]
    ldr r1, [sp, #32]
    cmp r8, r0
    bhs .Lprogress
    cmp r7, r1
    blhs .Lverify
.Ltoken:
    add r1, r9, r10, lsl #2
    tst r8, #1
    addne r1, r1, #2
    bl rareBit
    bhs .Lmatch
    ldr r0, [sp, #12]
    bl readLiteral
    cmp r10, #10
    subhs r10, r10, #3
    subs r10, r10, #3
    movlo r10, #0
    strb r0, [r8], #1
    b .Lnext
.Lmatch:
    add r1, r9, r10, lsl #1
    add r1, r1, #48
    bl rareBit
    blo .LnewDistance
    add r1, r1, #24
    bl rareBit
    bhs .Lselect
    add r1, r9, #144
    add r1, r1, r10, lsl #2
    tst r8, #1
    addne r1, r1, #2
    bl rareBit
    bhs .Lrepeat
    cmp r10, #7
    movlo r10, #9
    movhs r10, #11
    mov r3, #1
    b .Lcopy
.Lselect:
    add r1, r1, #24
    bl rareBit
    ldrlo r3, [sp]
    blo 1f
    add r1, r1, #24
    bl rareBit
    ldr r3, [sp, #4]
    ldrhs r0, [sp, #8]
    strhs r3, [sp, #8]
    movhs r3, r0
    ldr r0, [sp]
    str r0, [sp, #4]
1:
    str r11, [sp]
    mov r11, r3
.Lrepeat:
    add r1, r9, #772
    bl .Llength
    cmp r10, #7
    movlo r10, #8
    movhs r10, #11
    b .Lcopy
.LnewDistance:
    ldmia sp, {r0, r1}
    str r11, [sp]
    str r0, [sp, #4]
    str r1, [sp, #8]
    add r1, r9, #192
    bl .Llength
    cmp r10, #7
    movlo r10, #7
    movhs r10, #10
    cmp r3, #5
    movhs r0, #3
    sublo r0, r3, #2
    add r1, r9, #1344
    add r1, r1, #8
    add r1, r1, r0, lsl #7
    mov r2, #6
    bl tree
    cmp r0, #4
    addlo r11, r0, #1
    blo .Lcopy
    mov r2, r0, lsr #1
    sub r2, r2, #1
    and r11, r0, #1
    add r11, r11, #2
    cmp r0, #14
    bhs .Lfar
    lsl r11, r11, r2
    add r1, r9, #1856
    add r1, r1, #8
    add r1, r1, r11, lsl #1
    bl tree
    add r11, r11, r2
    b .Ldistance
.Lfar:
    sub r2, r2, #4
1:
    cmp r5, #0x1000000
    ldrblo ip, [r7], #1
    movlo r5, r5, lsl #8
    orrlo r6, ip, r6, lsl #8
    mov r5, r5, lsr #1
    cmp r6, r5
    subhs r6, r6, r5
    adc r11, r11, r11
    subs r2, r2, #1
    bne 1b
    add r1, r9, #2112
    add r1, r1, #8
    mov r2, #4
    bl tree
    add r11, r2, r11, lsl #4
.Ldistance:
    add r11, r11, #1
.Lcopy:
    @ Compare distances before pointer arithmetic, even for corrupt streams.
    @ 先检查距离和剩余空间，再计算源地址，防止损坏数据导致地址回绕。
    ldr r0, [sp, #12]
    ldr r1, [sp, #16]
    sub r0, r8, r0
    sub r1, r1, r8
    cmp r11, #0
    beq .Linvalid
    cmp r0, r11
    cmphs r1, r3
    blo .Linvalid
    sub r0, r8, r11
1:
    ldrb r1, [r0], #1
    subs r3, r3, #1
    strb r1, [r8], #1
    bne 1b
    b .Lnext
.Lprogress:
    ldr r0, [sp, #24]
    cmp r8, r0
    bhs .Lsave
    ldr r1, [sp, #76]
    mov r0, #0
    blx r1
    add r0, r8, #512
    ldr r1, [sp, #24]
    cmp r0, r1
    movhi r0, r1
    str r0, [sp, #28]
    b .Lnext
.Lsave:
    cmn r1, #1
    blne .Lverify
    ldr ip, [sp, #20]
    stmia ip, {r5, r6}
    str r7, [ip, #12]
    str r8, [ip, #20]
    str r10, [ip, #24]
    str r11, [ip, #28]
    ldmia sp, {r0-r2}
    add ip, ip, #32
    stmia ip, {r0-r2}
    mov r0, #0
    b .Lreturn
.Lverify:
    @ Before crossing the checked prefix, wait for the full archive CRC.
    @ 越过已校验的前段之前，必须等待整包 CRC 通过。
    ldr r0, =0x04000180
1:
    ldrh r1, [r0]
    and r1, r1, #15
    cmp r1, #10
    blo 1b
    bne .Linvalid
    mvn r1, #0
    str r1, [sp, #32]
    bx lr
.Linvalid:
    mvn r0, #0
.Lreturn:
    add sp, sp, #36
    pop {r4-r11, pc}
.size readTokens, .-readTokens
