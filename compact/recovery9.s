.syntax unified
.cpu arm946e-s
.thumb
.text

@ Only entered before caches, DTCM and the main archive are enabled.
@ 只在打开缓存、映射 DTCM 和读取主压缩包前进入。
.global recover9
.type recover9, %function
.thumb_func
recover9:
    movs r0, #1
    swi 0x1f
    movs r4, #4
    lsls r4, r4, #24
    movs r5, #0
    str r5, [r4]
    ldr r1, =0x04001000
    str r5, [r1]
    movs r1, #0xb0
1:  str r5, [r4, r1]
    adds r1, #4
    cmp r1, #0xe0
    blo 1b
    ldr r6, =0x04000204
    ldrh r1, [r6]
    ldr r2, =0x0880
    orrs r1, r2
    strh r1, [r6]
    ldr r6, =0x04000240
    ldr r2, =0x80808080
    str r2, [r6]
    strh r2, [r6, #4]
    strb r2, [r6, #6]
    strh r2, [r6, #8]
    push {r5}
    mov r0, sp
    ldr r1, =0x06800000
    ldr r2, =0x01029000
    swi 0x0c
    str r5, [r6]
    strh r5, [r6, #4]
    strb r5, [r6, #6]
    strh r5, [r6, #8]
    ldr r1, =0x04000304
    ldr r2, =0x820f
    strh r2, [r1]
    mov r0, sp
    ldr r1, =0x05000000
    ldr r2, =0x01000200
    swi 0x0c
    mov r0, sp
    ldr r1, =0x07000000
    ldr r2, =0x01000200
    swi 0x0c
    pop {r5}
    @ Neither P1 nor its stack survives loading a large ARM9 image.
    @ 卡带程序可能覆盖 P1 和栈，先转到卡头末尾的无栈等待代码。
    ldr r0, =0x027fff70
    adr r1, .Lpark
    movs r2, #(.Lend - .Lpark)
2:  subs r2, #4
    ldr r3, [r1, r2]
    str r3, [r0, r2]
    bne 2b
    ldr r1, =0x04000180
    ldr r2, =0xd00
    ldr r3, =0x027ffe24
    mov r9, r3
    bx r0

.balign 4
.arm
.Lpark:
    strh r2, [r1]
    @ ARM7 can already be executing card code when ARM9 next runs.
    @ 使用持久标志，避免卡端改写 IPC 后 ARM9 错过交接。
3:  ldr r2, .Lready
    cmp r2, #0
    beq 3b
    strh r5, [r1]
    @ Slot-2 returns here through the shared ARM9 entry until the card updates it.
    @ Slot-2 在卡端改写 ARM9 入口前重复执行本指令。
.Lentry:
    ldr pc, [r9]
.Lready:
    .word 0
.Lend:
.if (.Lentry - .Lpark) != 20
    .error "update the Slot-2 wait address in recovery7.s"
.endif
.size recover9, .-recover9
