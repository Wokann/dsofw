.syntax unified
.arm
.text
.global decodeGlyphs
.type decodeGlyphs, %function
@ r0 = output, r1 = input, r2 = byte count, r3 = initialized GlyphModel.
@ The fifth argument is the number of glyphs. As in fontcodec, return the
@ exact number of bytes consumed or zero on truncated input.
@ 第五个参数是字形数。归档已确认字形数非零且输入至少有四字节。
@ 返回实际读取字节数，输入不足时返回零。
decodeGlyphs:
    push {r4-r11, lr}
    ldr ip, [sp, #36]
    add r2, r1, r2
    push {r0-r2, ip}
    mov r9, r3
    mov r0, r1
    mov r4, #0
    mvn r5, #0
    mov r6, #0
    .rept 4
    ldrb ip, [r0], #1
    orr r6, ip, r6, lsl #8
    .endr
.Lglyph:
    mvn r7, #0
    mov r8, #512
.Lpixel:
    @ A group never crosses a halfword or glyph boundary.
    @ 每组像素都在同一个半字内，末尾四个像素也能整组处理。
    .rept 4
    @ Neighbor index and byte offset into the current position row.
    @ 由历史像素得到邻域编号和位置表内的半字偏移。
    and r1, r7, #0x700000
    and r2, r7, #0xe00
    orr r1, r1, r2, lsl #14
    mov r1, r1, lsr #18
    orr r1, r1, r7, lsr #30
    and r2, r1, #14
    add r1, r9, r1, lsl #1
    add r2, r8, r2
    ldrsh r3, [r1]
    ldrsh r10, [r9, r2]
    adds r11, r3, r10
    movle r11, #1
    cmp r11, #63
    movgt r11, #63
    sub ip, r5, r4
    mov ip, ip, lsr #6
    mla lr, ip, r11, r4
    @ Carry holds the decoded bit. Keep it until RRX has advanced history.
    @ 进位标志保留当前位，直到 RRX 将它移入历史。
    cmp lr, r6
    movhs r5, lr
    addlo r4, lr, #1
    rrx r7, r7
    @ Subtract (p + 7 - 64 * bit) >> 4, keeping the signed rounding.
    @ 用算术右移保留负值的取整规则，再从两项权重中减去该值。
    subhs r11, r11, #57
    addlo r11, r11, #7
    movs ip, r11, asr #4
    beq 1f
    sub r3, r3, ip
    sub r10, r10, ip
    strh r3, [r1]
    strh r10, [r9, r2]
1:
    eor r1, r4, r5
    cmp r1, #0x1000000
    bllo .Lbyte
    add r8, r8, #16
    .endr
    @ Flush a halfword every 16 pixels. / 每还原 16 个像素写出一个半字。
    tst r8, #255
    @ Carry is set after normalization. / 归一化后进位为 1。
    cmpne r8, #2624
    blo .Lpixel
    cmp r8, #2624
    blo .Lstore
    @ Four final bits, followed by twelve zero padding bits.
    @ 最后一个半字只存四个像素，其余十二位为零。
    ldr r1, [sp]
    mov r2, r7, lsr #28
    strh r2, [r1], #2
    str r1, [sp]
    ldr r1, [sp, #12]
    subs r1, r1, #1
    str r1, [sp, #12]
    bne .Lglyph
    ldr r1, [sp, #4]
    sub r0, r0, r1
    add sp, sp, #16
    pop {r4-r11, pc}
.Lstore:
    ldr r1, [sp]
    mov r2, r7, lsr #16
    strh r2, [r1], #2
    str r1, [sp]
    b .Lpixel
.Lbyte:
    ldr r1, [sp, #8]
    cmp r0, r1
    bhs .Ltruncated
    ldrb r1, [r0], #1
    mov r4, r4, lsl #8
    mov r5, r5, lsl #8
    orr r5, r5, #255
    orr r6, r1, r6, lsl #8
    eor r1, r4, r5
    cmp r1, #0x1000000
    blo .Lbyte
    bx lr
.Ltruncated:
    mov r0, #0
    add sp, sp, #16
    pop {r4-r11, pc}
.size decodeGlyphs, .-decodeGlyphs
