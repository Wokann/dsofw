.syntax unified
.arm
.text
.global decodeGlyph
.type decodeGlyph, %function
@ r0 = decoder, r1 = destination, r2 = first encoded row (0, 1 or 7),
@ r3 = GlyphRows with the initial history, exclusive row limit and prefixes.
@ 从第 0、1 或 7 行开始解码。r3 指向历史行、结束行和每行的复用前缀。
@ r5/r8 keep the interval, r7 walks all 132 cells without resetting at row ends.
@ r5/r8 保存区间，r7 依次走过 132 个像素位置，换行时无需重置。
decodeGlyph:
    push {r4-r11, lr}
    sub sp, sp, #60
    mov lr, r3
    str r0, [sp, #28]
    @ Seven copied rows occupy four halfwords and the low 13 bits of #4.
    @ 复制的七行共 77 位，在第 5 个半字的第 13 位继续写入。
    rsb r3, r2, r2, lsl #11
    cmp r2, #7
    addeq r1, r1, #8
    str r1, [sp, #32]
    ldrheq r3, [r1]
    add r1, r2, r2, lsl #1
    add r1, r1, r2, lsl #3
    str r3, [sp, #36]
    and ip, r1, #15
    str ip, [sp, #40]
    ldmia r0, {r5, r8, r9}
    @ r9 keeps the range code across pixels and rows. / r9 跨像素和行保留编码值。
    ldr r4, [r0, #20]
    add r7, r1, r1, lsl #3
    add r7, r4, r7, lsl #3
    @ Anchor each cell at weight[1]. The weight load advances to the next
    @ cell and the local table gives the distance back to the counter.
    @ r7 指向每个单元的第二个权重。读权重时前进一格，局部索引给出计数器回退量。
    add r7, r7, #1536
    add r7, r7, #72              @ Work.cell + 68 = 1540 + 68
    ldmia lr!, {r0, r1, r10, r11}
    add r3, lr, r2, lsl #1
    str r3, [sp, #44]
    str r10, [sp, #48]
    str r11, [sp, #52]
    ldr r3, =67127507
    ldr r10, =14336 + 16383 * 16
    add r10, r4, r10
    add r10, r10, r2
    ldr r11, =276480
    add r11, r4, r11
    stmia sp, {r0, r1, r3, r4, r10, r11}
.Lrow:
    @ Skip copied columns in both the row prefix and the position model.
    @ 前缀已包含复用列，位置模型也同步跳过这些列。
    ldr ip, [sp, #44]
    ldr r3, [sp, #52]
    add r7, r7, r3
    ldrh r6, [ip], #2
    str ip, [sp, #44]
.Lpixel:
    @ Fetch the row history, hash multiplier and both table bases together.
    @ 一次取回三行历史、散列乘数和两个表基址。
    @ LR holds the column in its low byte and the local weight in its upper half.
    @ LR 的低字节提供列移位量，高半字同时提供局部预测权重。
    ldr lr, [r7, #-4]
    ldmia sp, {r0-r2, r4, r10, r11}
    @ Multiply early. The shifted history contributes the low eleven bits
    @ of the previous row, matching the unsigned addition in fontcodec.
    @ 先乘行前缀，再把上一行低 11 位加到高端。与打包器的无符号加法一致。
    mul r2, r6, r2
    mov r0, r0, lsr lr
    mov r1, r1, lsr lr
    add r2, r2, r0, lsl #21
    and r3, r6, #7
    and ip, r0, #248
    orr r3, r3, ip
    and ip, r1, #240
    and r1, r1, #0xc0000
    orr r3, r3, ip, lsl #4
    orr r3, r3, r1, lsr #6
    @ Keep both sparse counter addresses for the conditional update.
    @ 取稀疏计数器时一并保存地址，供后面的条件更新使用。
    ldrb r2, [r11, r2, lsr #14]!
    ldrb r1, [r10, -r3, lsl #4]!
    @ The low ten bits select six neighbours through an ITCM lookup.
    @ 用低十位在 ITCM 查表，取出六个近邻组成的索引。
    mov r0, r3, lsl #22
    add r3, r4, #13312
    ldrb r0, [r3, r0, lsr #22]
    ldr r2, [r4, r2, lsl #2]
    sub r3, r7, r0
    ldrb r0, [r3]
    ldr ip, [r7], #72
    ldr r1, [r4, r1, lsl #2]
    ldr r0, [r4, r0, lsl #2]
    add r4, r4, #12032
    smultt lr, r0, lr
    smlatt lr, r2, ip, lr
    smlatb lr, r1, ip, lr
    @ Index the padded curve with the signed score.
    @ 先对带符号的分数右移，再定位到曲线对应的半字。
    mov lr, lr, asr #7
    ldr r4, [r4, lr, lsl #2]
    sub ip, r8, r5
    umull lr, ip, r4, ip
    add lr, ip, r5
    cmp lr, r9
    adc r6, r6, r6
    blo .Lzero
    @ The same 1/16 error threshold, tested against p or 1-p in Q32.
    @ 对 1 检查 p <= 15/16，对 0 检查 p >= 1/16。保持打包器的误差阈值。
    mov r8, lr
    cmp r4, #0xf0000000
    strbls r0, [r3]
    strbls r1, [r10]
    strbls r2, [r11]
.Lnormalize:
    @ If normalization is pending, CMP leaves C=Z=0. Otherwise test
    @ the prefix length. A complete row carries the two leading 1 bits.
    @ 需补字节时，CMP 令 C=Z=0。否则检查行前缀，完整行的第 21、20 位均为 1。
.macro nextPixel
    eor ip, r5, r8
    cmp ip, #0x1000000
    movshs ip, r6, lsr #21
    beq .Lpixel
    blo .Lread
.endm
    nextPixel
.LfinishRow:
    @ Reverse and append this row. At most one full halfword is ready.
    @ 反转后拼接本行，每行至多写出一个完整半字。
    ldr r4, [sp, #12]
    and r2, r6, #255
    mov r3, r6, lsr #8
    add r4, r4, #13056
    and r3, r3, #7
    ldrb r2, [r4, r2]
    ldrb r3, [r4, r3]
    add ip, sp, #32
    ldmia ip, {r4, r10, r11}
    lsl r2, r2, #3
    orr r2, r2, r3, lsr #5
    orr r10, r10, r2, lsl r11
    add r11, r11, #11
    cmp r11, #16
    strhhs r10, [r4], #2
    lsrhs r10, r10, #16
    subhs r11, r11, #16
    stmia ip, {r4, r10, r11}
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
    ldr r3, [sp, #48]
    cmp ip, r3
    blo .Lrow
    strh r10, [r4]
    ldr ip, [sp, #28]
    mov r0, #1
    stmia ip, {r5, r8, r9}
    add sp, sp, #60
    pop {r4-r11, pc}
.Lzero:
    add r5, lr, #1
    cmp r4, #0x10000000
    movhs r0, r0, lsr #8
    movhs r1, r1, lsr #8
    movhs r2, r2, lsr #8
    strbhs r0, [r3]
    strbhs r1, [r10]
    strbhs r2, [r11]
    nextPixel
    b .LfinishRow
.Lread:
    ldr ip, [sp, #28]
    ldr lr, [ip, #12]
    ldr r4, [ip, #16]
    cmp lr, r4
    bhs .Lerror
    ldrb r4, [lr], #1
    mov r5, r5, lsl #8
    orr r9, r4, r9, lsl #8
    str lr, [ip, #12]
    mov r8, r8, lsl #8
    orr r8, r8, #255
    b .Lnormalize
.Lerror:
    mov r0, #0
    add sp, sp, #60
    pop {r4-r11, pc}
.size decodeGlyph, .-decodeGlyph
