.syntax unified
.arm
.section .start,"ax"
.global _start
_start:
    msr cpsr_c, #0xdf
    mov r0, #0x04000000
    mov r1, #0
    str r1, [r0,#0x208]
    ldr sp, =__stack
    ldr r3, =stage
    bx r3
