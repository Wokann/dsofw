.syntax unified
.arm
.text
@ The range and code stay in r4/r5, the adaptation rate and input in r6/r7.
@ Shift before multiplying, exactly as get() does for the retail packing tool.
@ r4-r7 保存区间、编码值、更新速率与输入指针。先移位再乘，与 C 版 get 一致。
.macro bit
    .pushsection .text.fill, "ax"
.Lfill\@:
    ldrb ip, [r7], #1
    mov r4, r4, lsl #8
    orr r5, ip, r5, lsl #8
    b .Lsplit\@
    .popsection
    cmp r4, #0x1000000
    ldrh r11, [r10]
    blo .Lfill\@
.Lsplit\@:
    mov r0, r4, lsr #11
    mul ip, r0, r11
    cmp r5, ip
    adc r8, r8, r8
    rsblo r0, r11, #2048
    movlo r4, ip
    addlo r11, r11, r0, lsr r6
    subhs r4, r4, ip
    subhs r5, r5, ip
    subhs r11, r11, r11, lsr r6
    strh r11, [r10]
.endm

.global tree
.type tree, %function
tree:
    push {r0, r3-r11, lr}
    ldmia r0, {r4-r7}
    mov r3, r2
    mov r8, #1
    @ All trees have 1..8 levels. Enter the last r2 unrolled levels.
    @ 所有树深度均在 1 至 8 间，从末尾 r2 层开始。
    rsb r9, r2, #8
    mov r0, #(.LtreeEnd - .Ltree) / 8
    mul r9, r0, r9
    adr r0, .Ltree
    add pc, r0, r9
.Ltree:
    .rept 8
    add r10, r1, r8, lsl #1
    bit
    rrx r9, r9
    .endr
.LtreeEnd:
    pop {r0, r1}
    stmia r0, {r4-r7}
    cmp r1, #0
    mov r2, #1
    subeq r0, r8, r2, lsl r3
    rsbne r3, r3, #32
    movne r0, r9, lsr r3
    pop {r4-r11, pc}
.size tree, .-tree

.global readLiteral
.type readLiteral, %function
@ r2 is the expected byte, or 256 for the ordinary tree. Use the ordinary
@ tree for the remaining bits after the first mismatch.
@ r2 为匹配字节或 256。失配后的剩余位改用普通字面量树。
readLiteral:
    push {r0, r4-r11, lr}
    ldmia r0, {r4-r7}
    mov r8, #1
    cmp r2, #256
    bhs .Lordinary
    mov r2, r2, lsl #24
.Lmatch:
    tst r2, #0x80000000
    addeq r3, r8, #256
    addne r3, r8, #512
    add r10, r1, r3, lsl #1
    bit
    teq r2, r8, lsl #31
    mov r2, r2, lsl #1
    bmi .Lresume
    cmp r8, #256
    blo .Lmatch
    b .Lreturn
.Lresume:
    @ The leading one in r8 marks the number of bits already decoded.
    @ r8 最高的 1 标出已解位数，失配后跳过相应的普通位。
    clz r3, r8
    rsb r3, r3, #31
    mov r0, #(.Lreturn - .Lordinary) / 8
    mul r3, r0, r3
    adr r0, .Lordinary
    add pc, r0, r3
.Lordinary:
    .rept 8
    add r10, r1, r8, lsl #1
    bit
    .endr
.Lreturn:
    pop {r0}
    stmia r0, {r4-r7}
    and r0, r8, #255
    pop {r4-r11, pc}
.size readLiteral, .-readLiteral
