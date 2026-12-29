.equ P345DecodeOutputLimitAddress, 0x023FE000
.text
.arm
.global DecompressP345
.type DecompressP345,@function

@ r0 = output, r1 = packed data. Reject output past main RAM. / 检查解压终点，越界返回零。
DecompressP345:
    stmdb sp!, {r4, r5, r6, r7, r8, r9, r10, r11, r12, lr}
    sub sp, sp, #0x4
    ldr r4, [r1, #0x4]
    eor r5, r4, r4, ror #0x10
    bic r5, r5, #0xff0000
    mov r4, r4, ror #0x8
    eor r4, r4, r5, lsr #0x8
    bic r4, r4, #0xff000000
    str r4, [sp, #0x0]
    add r5, r0, r4
    ldr r6, OutputLimit
    cmp r5, r6
    bls InitStreams
    mov r0, #0x0
    add sp, sp, #0x4
    bl RestoreDecoder

@ Interleaved fields at +0, +8, +16, +24, +32: bit count, base ID, cursor, word, root.
@ 两路状态交错存放，依次为已读位数、首个节点编号、读指针、当前字和树根。
InitStreams:
    ldr r5, [r1, #0x8]
    eor r6, r5, r5, ror #0x10
    bic r6, r6, #0xff0000
    mov r5, r5, ror #0x8
    eor r5, r5, r6, lsr #0x8
    ldr r2, LengthStream
    add r3, r1, #0xc
    str r3, [r2, #0x10]
    add r3, r1, r5
    str r3, [r2, #0x14]
    mov r3, #0x0
    str r3, [r2, #0x0]
    str r3, [r2, #0x4]
    mov r3, #0x200
    str r3, [r2, #0x8]
    mov r3, #0x800
    str r3, [r2, #0xc]
    ldr r11, LengthStream
    mov r12, #0x20
    bl ReadP345Bits
    ldr r11, DistanceStream
    mov r12, #0x20
    bl ReadP345Bits
    ldr r11, LengthStream
    ldr r2, TreeStack
    mov r1, r2
    ldr r5, [r11, #0x8]
    mov r6, r5

@ Push both branches for internal nodes. Leaves carry 9 bits. / 内节点压入两条分支，叶值占 9 位。
BuildLengthTree:
    ldr r8, [r11, #0x0]
    ldr r9, [r11, #0x10]
    ldr r10, [r11, #0x18]
    mov r7, r10, lsr #0x1f
    cmp r8, #0x1f
    bne ShiftLengthBit
    ldr r3, [r9], #0x4
    eor r10, r3, r3, ror #0x10
    bic r10, r10, #0xff0000
    mov r3, r3, ror #0x8
    eor r3, r3, r10, lsr #0x8
    str r9, [r11, #0x10]
    mov r8, #0x0
    b SaveLengthBit
ShiftLengthBit:
    mov r3, r10, lsl #0x1
    add r8, r8, #0x1
SaveLengthBit:
    str r3, [r11, #0x18]
    str r8, [r11, #0x0]
    cmp r7, #0x0
    beq ReadLengthLeaf
    orr r8, r5, #0x8000
    orr r9, r5, #0x4000
    strh r8, [r2], #0x2
    strh r9, [r2], #0x2
    add r5, r5, #0x1
    add r6, r6, #0x1
    b BuildLengthTree
ReadLengthLeaf:
    mov r12, #0x9
    bl ReadP345Bits
    mov r10, #0x4000
    ldr r12, LengthZero
    ldr r3, LengthOne
    sub r10, r10, #0x1
AttachLengthChild:
    ldrh r8, [r2, #-0x2]!
    and r9, r8, r10
    mov lr, r9, lsl #0x1
    tst r8, #0x8000
    beq AttachLengthZero
    strh r7, [r3, lr]
    mov r7, r9
    cmp r2, r1
    bne AttachLengthChild
    b SaveLengthRoot
AttachLengthZero:
    strh r7, [r12, lr]
    mov r5, r6
    b BuildLengthTree
SaveLengthRoot:
    str r7, [r11, #0x20]
    ldr r11, DistanceStream
    ldr r2, TreeStack
    mov r1, r2
    ldr r5, [r11, #0x8]
    mov r6, r5

@ Distance leaves use 11 bits. / 距离树的叶值占 11 位。
BuildDistanceTree:
    ldr r8, [r11, #0x0]
    ldr r9, [r11, #0x10]
    ldr r10, [r11, #0x18]
    mov r7, r10, lsr #0x1f
    cmp r8, #0x1f
    bne ShiftDistanceBit
    ldr r3, [r9], #0x4
    eor r10, r3, r3, ror #0x10
    bic r10, r10, #0xff0000
    mov r3, r3, ror #0x8
    eor r3, r3, r10, lsr #0x8
    str r9, [r11, #0x10]
    mov r8, #0x0
    b SaveDistanceBit
ShiftDistanceBit:
    mov r3, r10, lsl #0x1
    add r8, r8, #0x1
SaveDistanceBit:
    str r3, [r11, #0x18]
    str r8, [r11, #0x0]
    cmp r7, #0x0
    beq ReadDistanceLeaf
    orr r8, r5, #0x8000
    orr r9, r5, #0x4000
    strh r8, [r2], #0x2
    strh r9, [r2], #0x2
    add r5, r5, #0x1
    add r6, r6, #0x1
    b BuildDistanceTree
ReadDistanceLeaf:
    mov r12, #0xb
    bl ReadP345Bits
    mov r10, #0x4000
    ldr r12, DistanceZero
    ldr r3, DistanceOne
    sub r10, r10, #0x1
AttachDistanceChild:
    ldrh r8, [r2, #-0x2]!
    and r9, r8, r10
    mov lr, r9, lsl #0x1
    tst r8, #0x8000
    beq AttachDistanceZero
    strh r7, [r3, lr]
    mov r7, r9
    cmp r2, r1
    bne AttachDistanceChild
    b SaveDistanceRoot
AttachDistanceZero:
    strh r7, [r12, lr]
    mov r5, r6
    b BuildDistanceTree
SaveDistanceRoot:
    str r7, [r11, #0x20]

@ Values below 256 are literal bytes. / 小于 256 的叶值直接写出。
DecodeToken:
    cmp r4, #0x0
    beq DecodeDone
    ldr r11, LengthStream
    ldr r1, LengthZero
    ldr r2, LengthOne
    ldr r5, [r11, #0x20]
    ldr r8, [r11, #0x0]
    ldr r9, [r11, #0x10]
    ldr r10, [r11, #0x18]
WalkLengthTree:
    cmp r5, #0x200
    bcc FinishLength
    mov r7, r10, lsr #0x1f
    cmp r8, #0x1f
    bne ShiftLengthCode
    ldr r10, [r9], #0x4
    eor r3, r10, r10, ror #0x10
    bic r3, r3, #0xff0000
    mov r10, r10, ror #0x8
    eor r10, r10, r3, lsr #0x8
    mov r8, #0x0
    b SelectLengthChild
ShiftLengthCode:
    mov r10, r10, lsl #0x1
    add r8, r8, #0x1
SelectLengthChild:
    mov r3, r5, lsl #0x1
    cmp r7, #0x0
    ldreqh r5, [r1, r3]
    ldrneh r5, [r2, r3]
    b WalkLengthTree
FinishLength:
    str r8, [r11, #0x0]
    str r9, [r11, #0x10]
    str r10, [r11, #0x18]
    cmp r5, #0x100
    bcs DecodeDistance
    strb r5, [r0], #0x1
    sub r4, r4, #0x1
    b DecodeToken
DecodeDistance:
    ldr r11, DistanceStream
    ldr r1, DistanceZero
    ldr r2, DistanceOne
    ldr r6, [r11, #0x20]
    ldr r8, [r11, #0x0]
    ldr r9, [r11, #0x10]
    ldr r10, [r11, #0x18]
WalkDistanceTree:
    cmp r6, #0x800
    bcc FinishDistance
    mov r7, r10, lsr #0x1f
    cmp r8, #0x1f
    bne ShiftDistanceCode
    ldr r10, [r9], #0x4
    eor r3, r10, r10, ror #0x10
    bic r3, r3, #0xff0000
    mov r10, r10, ror #0x8
    eor r10, r10, r3, lsr #0x8
    mov r8, #0x0
    b SelectDistanceChild
ShiftDistanceCode:
    mov r10, r10, lsl #0x1
    add r8, r8, #0x1
SelectDistanceChild:
    mov r3, r6, lsl #0x1
    cmp r7, #0x0
    ldreqh r6, [r1, r3]
    ldrneh r6, [r2, r3]
    b WalkDistanceTree

@ Copy length = code - 253, distance = index + 1. / 从已输出的字节中向前复制，允许重叠。
FinishDistance:
    str r8, [r11, #0x0]
    str r9, [r11, #0x10]
    str r10, [r11, #0x18]
    sub r3, r0, r6
    sub r5, r5, #0xfd
    sub r3, r3, #0x1
    sub r4, r4, r5
CopyMatch:
    ldrb r11, [r3], #0x1
    subs r5, r5, #0x1
    strb r11, [r0], #0x1
    bne CopyMatch
    b DecodeToken
DecodeDone:
    ldr r0, [sp], #0x4
RestoreDecoder:
    ldmia sp!, {r4, r5, r6, r7, r8, r9, r10, r11, r12, lr}
    bx lr

@ Private ABI: r11 = stream, r12 = bit count, r7 = result. / 内部约定用 r11 传位流、r12 传位数、r7 返回结果。
ReadP345Bits:
    ldr r8, [r11, #0x0]
    ldr r9, [r11, #0x10]
    ldr r10, [r11, #0x18]
    mov r7, #0x20
    sub r7, r7, r12
    mov r7, r10, lsr r7
    add r3, r8, r12
    cmp r3, #0x20
    beq RefillStream
    bcc ShiftStream
    ldr r3, [r9], #0x4
    eor r10, r3, r3, ror #0x10
    bic r10, r10, #0xff0000
    mov r3, r3, ror #0x8
    eor r3, r3, r10, lsr #0x8
    str r9, [r11, #0x10]
    mov r10, #0x40
    sub r9, r10, r12
    sub r9, r9, r8
    mov r9, r3, lsr r9
    orr r7, r7, r9
    sub r12, r12, #0x20
    add r8, r8, r12
    str r8, [r11, #0x0]
    mov r12, r3, lsl r8
    str r12, [r11, #0x18]
    bx lr
RefillStream:
    ldr r3, [r9], #0x4
    eor r10, r3, r3, ror #0x10
    bic r10, r10, #0xff0000
    mov r3, r3, ror #0x8
    eor r3, r3, r10, lsr #0x8
    str r9, [r11, #0x10]
    str r3, [r11, #0x18]
    mov r3, #0x0
    str r3, [r11, #0x0]
    bx lr
ShiftStream:
    mov r3, r10, lsl r12
    str r3, [r11, #0x18]
    add r10, r8, r12
    str r10, [r11, #0x0]
    bx lr
OutputLimit:	.word P345DecodeOutputLimitAddress
LengthStream:	.word P345DecodeWorkspace
DistanceStream:	.word P345DecodeWorkspace + 4
TreeStack:	.word P345TreeStack
LengthZero:	.word P345LengthZeroChildren
LengthOne:	.word P345LengthOneChildren
DistanceZero:	.word P345DistanceZeroChildren
DistanceOne:	.word P345DistanceOneChildren
