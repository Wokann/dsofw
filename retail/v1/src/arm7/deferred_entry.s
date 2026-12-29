.text
.arm
.global DeferredEntry
@ Runs after the ARM7 image is in place. / 在 ARM7 镜像就位后执行。
DeferredEntry:
    sub r0, pc, #36
    ldr r1, [pc, #-20]
    mov r2, #5
    swi 0xc0000
    ldr r12, [pc, #-28]
    mov lr, r12
    mov r0, #0
    mov r1, r0
    mov r2, r0
    bx r12
