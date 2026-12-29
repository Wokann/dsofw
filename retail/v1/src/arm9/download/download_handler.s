.text
.arm
.global DownloadPatchCode
.type DownloadPatchCode,@function

@ The game runs this block after the firmware copies it to main RAM.
@ 固件将整段复制到主内存后，由下载程序执行。
.equ PatchRecord, 0x02005200
.equ PatchCalls, PatchRecord + 0x8c
.equ ResultBuffer, 0x02005100
.equ KeyBuffer, ResultBuffer + 20

DownloadPatchCode:
    b DispatchPatch

InstallPatch:
    stmdb sp!, {lr}
    ldr r3, InstallCalls
    ldr r0, [r3, #16]
    ldr r1, [r3, #32]
    str r1, [r0, #24]
    ldr r0, [r3, #20]
    ldr r1, [r0, #40]
    orr r1, r1, #0x10000000
    str r1, [r0, #40]
    ldr r1, IdleInstruction
    str r1, [r0, #252]
    mov r2, #40
    add r1, r0, #60
    adr r0, CopiedHandler
    ldr r3, [r3, #8]
    blx r3
    ldmia sp!, {lr}
    bx lr

@ This handler is copied again and uses offsets relative to its second location.
@ 下列处理程序还会被复制一次，内部相对偏移以第二处为准。
CopiedHandler:
    mov r5, #0
    ldr r12, [r7]
    cmp r12, #0x66
    moveq r4, #0xea
    streqb r4, [pc, #-41]
    mcreq p15, 0, r5, c7, c5, 0
    and r12, r12, #7
    ldr r3, HandlerRecord
    b DispatchPatch
HandlerRecord:	.word PatchRecord
IdleInstruction:
    b IdleInstruction
InstallCalls:	.word PatchCalls

DispatchPatch:
    stmdb sp!, {r4, r7, lr}
    ldr r7, DispatchCalls
    cmp r0, #0
    bne ResumeGame
    ldr r0, [r7, #28]
    ldr r1, KeyAddress
    mov r2, #64
    ldr r4, [r7, #8]
    blx r4
    mov r1, #64
    str r1, [sp, #-4]!
    ldr r0, ResultAddress
    mov r1, r6
    mov r2, r5
    ldr r3, KeyAddress
    ldr r4, [r7, #12]
    blx r4
    add sp, sp, #4
    ldr r0, ResultAddress
    sub r1, r7, #40
    mov r2, #20
    ldr r4, [r7, #24]
    blx r4
    cmp r0, #0
    ldrne r4, [r7]
    blxne r4
ResumeGame:
    ldr r4, [r7, #4]
    blx r4
    ldmia sp!, {r4, r7, lr}
    bx lr

DispatchCalls:	.word PatchCalls
KeyAddress:	.word KeyBuffer
ResultAddress:	.word ResultBuffer
