.syntax unified
.cpu arm7tdmi
.thumb
.text
.global recover7
.type recover7, %function
.thumb_func
recover7:
    @ This path must not fetch any code or tables from the secondary image.
    @ 救砖时会读取用户设置，但不依赖二级固件或菜单资源。
    ldr r5, =0x04000180
    movs r0, #12
    lsls r0, r0, #8
    strh r0, [r5]
    movs r0, #0
    movs r1, #0
    movs r2, #1
    bl .Lpm
    movs r0, #0
    movs r1, #0x3d
    movs r2, #0
    bl .Lpm
    @ Read the two settings pages outside the main archive, as on V8a.
    @ 从主包之外的用户设置区读取两份设置，沿用 V8a 的选择顺序。
    ldr r0, =SettingsOffset
    ldr r4, =0x027ffc80
    movs r1, r4
    movs r2, #0x60
    lsls r2, r2, #2
    ldr r3, =0x2437
    bl .Lbios
    movs r0, r4
    adds r0, #0x70
    ldrh r1, [r0]
    adds r0, #0x80
    adds r0, #0x80
    ldrh r2, [r0]
    cmp r2, r1
    bls 1f
    subs r0, #0x70
    movs r1, r4
    movs r2, #32
    swi 0x0c
1:  ldr r3, =0x119d
    bl .Lbios
    ldr r1, =0x8a00
    movs r0, #0x84
    bl .Lspi
    ldr r1, =0x8200
    movs r0, #0
    bl .Lspi
    ldr r0, =0x040000b0
    movs r1, #0
    movs r2, #44
2:  str r1, [r0,r2]
    subs r2, #4
    bpl 2b
    ldr r0, =0x04000304
    movs r1, #1
    strh r1, [r0]
    movs r0, r1
    lsls r1, r1, #10
    swi 8
3:  ldrh r0, [r5]
    lsls r0, r0, #28
    lsrs r0, r0, #28
    cmp r0, #13
    bne 3b
    @ The game may replace the ARM7 loader. Move the PC-relative tail above its stack.
    @ 游戏可能覆盖 P2，把仅用相对寻址的尾段移至栈上方。
    adr r0, .Ltail
    ldr r1, =0x0380f800
    movs r3, r1
    adr r2, .Lend
    subs r2, r2, r0
4:  subs r2, #4
    ldr r4, [r0,r2]
    str r4, [r1,r2]
    bne 4b
    adds r3, #1
    bx r3
.Lpm:
    ldr r3, =0x2369
.Lbios:
    bx r3
.Lspi:
    ldr r3, =0x040001c0
5:  ldrh r2, [r3]
    lsls r2, r2, #24
    bmi 5b
    strh r1, [r3]
    strh r0, [r3, #2]
6:  ldrh r2, [r3]
    lsls r2, r2, #24
    bmi 6b
    ldrh r0, [r3, #2]
    bx lr
.ltorg
.balign 4
.Ltail:
    ldr r4, =0x027ffe00
    ldr r0, =0x027ff800
    ldr r1, [r0, #12]
    cmp r1, #0
    bne .Lslot2
    @ The cold BIOS checked the logo and header and prepared the first area.
    @ 只使用 BIOS 已完成卡头和标志检查、已准备首段的 Slot-1 卡。
    ldrh r1, [r0, #8]
    ldr r2, =0x027fff5e
    ldrh r2, [r2]
    cmp r1, r2
    bne .Lstop
    ldr r1, =0x027ffc00
    ldmia r0!, {r2,r3,r6,r7}
    stmia r1!, {r2,r3,r6,r7}
    ldmia r0!, {r2,r3}
    stmia r1!, {r2,r3}
    movs r6, #32
    bl .Lsection
    movs r6, #48
    bl .Lsection
    ldr r0, [r4,#0x34]
    b .Lrelease
.Lslot2:
    @ Start at the ROM base like menu PassMe. Reject open-bus reads.
    @ 与菜单 PassMe 一样执行卡带首条指令，先排除空总线。
    ldr r0, =0x08000000
    ldr r1, [r0]
    cmp r1, #0
    beq .Lstop
    adds r1, #1
    beq .Lstop
    ldr r2, =0x00010001           @ address echo 0x00010000 + 1 / 地址回显值加 1
    cmp r1, r2
    beq .Lstop
    @ Last instruction of the ARM9 wait loop at 0x027fff70 + 20.
    @ ARM9 等待循环最后一条指令，见 recovery9.s。
    ldr r1, =0x027fff84
    str r1, [r4,#0x24]
    str r0, [r4,#0x34]
.Lrelease:
    movs r1, #0
    strh r1, [r5]
    @ Publish last, after installing both entry points. See recovery9.s.
    @ 两核入口就绪后发布交接标志，由 ARM9 无栈循环读取。
    ldr r2, =0x027fff88
    str r0, [r2]
    bx r0
.Lstop:
    b .Lstop
.Lsection:
    @ r0 ROM address, r1 entry, r2 destination, r3 bytes.
    @ 所有地址和长度先检查，再向目标内存写入。
    push {r4-r7,lr}
    adds r0, r4, r6
    movs r7, r0
    ldmia r7!, {r0-r3}
    movs r7, #3
    ands r7, r1
    cmp r7, #2
    beq .Lstop
    subs r1, r1, r2
    cmp r1, r3
    bhs .Lstop
    adds r7, r0, r3
    bcs .Lstop
    lsls r7, r0, #23
    bne .Lstop
    movs r7, r2
    orrs r7, r3
    lsls r7, r7, #30
    bne .Lstop
    adds r7, r2, r3
    bcs .Lstop
    ldr r1, =0x02000000
    cmp r2, r1
    blo .Lstop
    ldr r1, =0x023ff800
    cmp r7, r1
    bhi .Lwram
    cmp r6, #48
    bne .Lmain
    ldr r1, [r4, #0x28]
    cmp r7, r1
    bls .Lmain
    ldr r7, [r4, #0x2c]
    adds r1, r1, r7
    cmp r2, r1
    bhs .Lmain
    b .Lstop
.Lwram:
    cmp r6, #48
    bne .Lstop
    ldr r1, =0x037f8000
    cmp r2, r1
    blo .Lstop
    ldr r1, =0x0380f000
    cmp r7, r1
    bhi .Lstop
.Lmain:
    movs r1, #0x80
    lsls r1, r1, #8
    subs r1, r1, r0
    bls .Lcopy
    cmp r6, #32
    bne .Lstop
    @ The BIOS only preloads the first area at or below this address.
    @ 超过此起点时 BIOS 不会预装首段，不能当成已就绪的卡带程序。
    ldr r7, =0x023bfe00
    cmp r2, r7
    bhi .Lstop
    movs r7, #0x40
    lsls r7, r7, #8
    cmp r1, r7
    bhi .Lstop
    lsls r7, r0, #20
    bne .Lstop
    adds r2, r2, r1
    adds r0, r0, r1
    subs r3, r3, r1
    bls .Ldone
.Lcopy:
    @ Count all 128 words, including the discarded end of a short section.
    @ 每块必须收齐 128 个字，末块超出程序长度的部分只读不写。
    ldr r1, [r4,#0x60]
    ldr r6, =0xa1000000
    orrs r6, r1
    ldr r4, =0x040001a4
    ldr r5, =0x04100010
    lsrs r0, r0, #8
    movs r1, #0xb7
    lsls r1, r1, #24
    orrs r0, r1
.Lblock:
    movs r1, r0
    strb r1, [r4,#7]
    lsrs r1, r1, #8
    strb r1, [r4,#6]
    lsrs r1, r1, #8
    strb r1, [r4,#5]
    lsrs r1, r1, #8
    strb r1, [r4,#4]
    lsrs r1, r1, #8
    str r1, [r4,#8]
    str r6, [r4]
    movs r1, #128
    mov r12, r1
    movs r7, #1
    lsls r7, r7, #20
.Lpoll:
    subs r7, #1
    beq .Lstop
    ldr r1, [r4]
    lsls r1, r1, #9
    bcc .Lbusy
    mov r1, r12
    subs r1, #1
    bmi .Lstop
    mov r12, r1
    ldr r1, [r5]
    subs r3, #4
    bmi .Lbusy
    stmia r2!, {r1}
.Lbusy:
    ldr r1, [r4]
    cmp r1, #0
    bmi .Lpoll
    mov r1, r12
    cmp r1, #0
    bne .Lstop
    adds r0, #2
    cmp r3, #0
    bgt .Lblock
.Ldone:
    pop {r4-r7}
    pop {r0}
    bx r0
.ltorg
.balign 4
.Lend:
.global RecoveryTailBytes
.equ RecoveryTailBytes, .Lend - .Ltail
.size recover7, .-recover7
