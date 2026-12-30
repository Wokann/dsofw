.syntax unified
.arm
.text
.global decodeGlyph
.type decodeGlyph, %function
@ Decode an 11x12 bitmap, optionally starting with one blank row.
@ r0 = decoder, r1 = destination, r2 = first encoded row (0 or 1).
@ 解出一个 11x12 字形，首行为空时从第 1 行开始。
@ r5/r8 keep the interval, r7 walks all 132 cells without resetting at row ends.
@ r5/r8 保存区间，r7 依次走过 132 个像素位置，换行时无需重置。
decodeGlyph:
    push {r4-r11, lr}
    sub sp, sp, #44
    str r0, [sp, #28]
    str r1, [sp, #32]
    rsb r3, r2, r2, lsl #11
    add r1, r2, r2, lsl #1
    add r1, r1, r2, lsl #3
    str r3, [sp, #36]
    str r1, [sp, #40]
    ldmia r0, {r5, r8, r9}
    str r9, [sp, #24]
    ldr r4, [r0, #20]
    add r7, r1, r1, lsl #3
    add r7, r4, r7, lsl #3
    add r7, r7, #1536
    add r7, r7, #4
    mvn r0, #0
    mvn r1, #0
    ldr r3, =2654435769
    ldr r10, =14304 + 16383 * 16
    add r10, r4, r10
    add r10, r10, r2
    ldr r11, =276448
    add r11, r4, r11
    stmia sp, {r0, r1, r3, r4, r10, r11}
.Lrow:
    mov r6, #2048
    sub r6, r6, #1
.Lpixel:
    @ Fetch the row history, hash multiplier and both table bases together.
    @ 一次取回三行历史、散列乘数和两个表基址。
    @ The prefix starts at bit 10. Its top bit advances once per pixel.
    @ 前缀最高位从第 10 位开始，每个像素向左移动一位，可据此得到列号。
    clz ip, r6
    ldmia sp, {r0-r2, r4, r10, r11}
    rsb ip, ip, #21
    and r3, r6, #7
    mov r0, r0, lsr ip
    mov r1, r1, lsr ip
    and ip, r0, #248
    orr r3, r3, ip
    and ip, r1, #112
    and r1, r1, #0xe0000
    orr r3, r3, ip, lsl #4
    orr r3, r3, r1, lsr #6
    lsl r0, r0, #22
    mov ip, r6, lsl #10
    orr r0, ip, r0, lsr #22
    mul r2, r0, r2
    @ Keep the two sparse counter addresses for the optional training step.
    @ 取稀疏计数器时一并保存地址，供后面的条件更新使用。
    ldrb r1, [r10, -r3, lsl #4]!
    and r0, r3, #3
    ldrb r2, [r11, r2, lsr #14]!
    @ Local context uses bits 0,1,4,5,6,9 of mid. / 取六个相邻像素。
    and ip, r3, #112
    orr r0, r0, ip, lsr #2
    tst r3, #512
    orrne r0, r0, #32
    add r9, r7, r0
    ldrb r0, [r9]
    ldr ip, [r7, #64]
    ldr lr, [r7, #68]
    ldr r2, [r4, r2, lsl #2]
    ldr r1, [r4, r1, lsl #2]
    smultb r3, r2, lr
    ldr r0, [r4, r0, lsl #2]
    smlatt r3, r1, ip, r3
    smlatb r3, r0, ip, r3
    @ Index the padded curve with the signed score.
    @ 先对带符号的分数右移，再定位到曲线对应的半字。
    add ip, r4, #12800
    mov r3, r3, asr #14
    add ip, ip, r3, lsl #1
    ldrh r3, [ip]
    sub ip, r8, r5
    mov lr, r3, lsl #16
    umull r4, lr, ip, lr
    ldr r4, [sp, #24]
    add lr, lr, r5
    cmp lr, r4
    movhs r8, lr
    addlo r5, lr, #1
    adc r6, r6, r6
    rsbhs r3, r3, #65536
.Lnormalize:
    eor ip, r5, r8
    cmp ip, #0x1000000
    blo .Lread
    cmp r3, #3072
    blo .Ladvance
    tst r6, #1
    rsbeq r3, r3, #0
    mov lr, r3, lsl #2
    mov r3, #1
    @ SMLAWT adds one to floor(error * score / 16384). Shift
    @ once more to match (error * score + 16384) >> 15.
    @ 先取乘积高位，再加一右移，与 C 端有符号乘积加 16384 后右移 15 位相同。
.macro train ctr, slot, offset
    smlawt ip, lr, \ctr, r3
    ldrsh r4, [r7, #\offset]
    movne \ctr, \ctr, lsr #8
    strb \ctr, [\slot]
    add r4, r4, ip, asr #1
    strh r4, [r7, #\offset]
.endm
    train r0, r9, 64
    train r1, r10, 66
    train r2, r11, 68
.Ladvance:
    add r7, r7, #72
    tst r6, #0x200000
    beq .Lpixel
    @ Reverse and append this row. At most one full halfword is ready.
    @ 反转后拼接本行，每行至多写出一个完整半字。
    ldr r4, [sp, #12]
    and r2, r6, #255
    mov r3, r6, lsr #8
    add r4, r4, #11008
    and r3, r3, #7
    add r4, r4, #36
    ldrb r2, [r4, r2]
    ldrb r3, [r4, r3]
    add ip, sp, #32
    ldmia ip, {r9-r11}
    lsl r2, r2, #3
    orr r2, r2, r3, lsr #5
    orr r10, r10, r2, lsl r11
    add r11, r11, #11
    cmp r11, #16
    strhhs r10, [r9], #2
    lsrhs r10, r10, #16
    subhs r11, r11, #16
    stmia ip, {r9-r11}
    @ Keep bits 4..16 of the two older rows together in bits 4..29.
    @ 两个旧行的第 4 到 16 位分别放在第 4 到 16 位和第 17 到 29 位。
    ldmia sp, {r0, r1}
    ldr ip, [sp, #16]
    lsl r0, r0, #15
    lsr r1, r1, #4
    lsl r1, r1, #17
    orr r1, r1, r0, lsr #15
    ldr r0, =0xffff001f
    orr r0, r0, r2, lsl #5
    stmia sp, {r0, r1}
    add ip, ip, #1
    str ip, [sp, #16]
    @ A middle-table entry has stride 16. Its low nibble tracks the row.
    @ 中间表每项占 16 字节，指针的低四位就是行号。
    and ip, ip, #15
    cmp ip, #12
    blo .Lrow
    strh r10, [r9]
    ldr ip, [sp, #28]
    ldr r9, [sp, #24]
    mov r0, #1
    stmia ip, {r5, r8, r9}
    add sp, sp, #44
    pop {r4-r11, pc}
.Lread:
    ldr ip, [sp, #28]
    ldr lr, [ip, #12]
    ldr ip, [ip, #16]
    cmp lr, ip
    bhs .Lerror
    ldrb ip, [lr], #1
    mov r5, r5, lsl #8
    orr r4, ip, r4, lsl #8
    ldr ip, [sp, #28]
    str r4, [sp, #24]
    str lr, [ip, #12]
    mov r8, r8, lsl #8
    orr r8, r8, #255
    b .Lnormalize
.Lerror:
    mov r0, #0
    add sp, sp, #44
    pop {r4-r11, pc}
.size decodeGlyph, .-decodeGlyph
