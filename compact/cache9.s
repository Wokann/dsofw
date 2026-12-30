.syntax unified
.arm
.text
.global EnableDecoderCache
.type EnableDecoderCache, %function
@ Enable caching once ARM7 has published the cache-line-aligned prefix.
@ Do not touch later archive lines until the final SPI byte has arrived.
@ ARM7 发布整缓存行对齐的首段后启用缓存。收到完成通知前不读取后续数据。
EnableDecoderCache:
    mrc p15,0,r0,c1,c0,0
    ldr r1,=0x000f9005
    bic r0,r0,r1
    mcr p15,0,r0,c1,c0,0
    mov r1,#0
    mcr p15,0,r1,c7,c10,4
    mcr p15,0,r1,c7,c5,0
    mcr p15,0,r1,c7,c6,0
    mcr p15,0,r1,c6,c2,0
    @ Cache literal counters and the common three-row glyph patterns.
    @ 缓存字面量计数以及常用的三行字形邻域。
    ldr r1,=0x02044017
    mcr p15,0,r1,c6,c7,0
    ldr r1,=0x04000033  @ I/O
    mcr p15,0,r1,c6,c0,0
    ldr r1,=0x0200002b  @ 4 MiB main RAM, uncached data for both CPUs
    mcr p15,0,r1,c6,c1,0
    ldr r1,=0x02000023  @ 256 KiB archive
    @ Use region 3. The original startup reprograms it but leaves region 2 alone.
    mcr p15,0,r1,c6,c3,0
    @ Region 5 covers only the read-only bootstrap and its literal pools.
    @ 区域 5 仅覆盖只读引导程序和常量池，原入口会重设该区域。
    ldr r1,=0x0210001f
    mcr p15,0,r1,c6,c5,0
    @ Private 16 KiB DTCM overlays the first part of scratch. Keep it
    @ outside the data cache and write buffer using higher priority region 4.
    @ 工作区前 16 KiB 映射为 ARM9 私有 DTCM，区域 4 禁止缓存和写缓冲。
    ldr r1,=0x0204001b
    mcr p15,0,r1,c6,c4,0
    ldr r1,=0x0204000a
    mcr p15,0,r1,c9,c1,0
    orr r0,r0,#0x10000
    @ Keep the stack cached. Most sparse counters use uncached access.
    @ 栈保留缓存，大部分稀疏计数器直接读写主存。
    ldr r1,=0x020f001f
    mcr p15,0,r1,c6,c6,0
    mov r1,#0x22
    mcr p15,0,r1,c2,c0,1
    mov r1,#0xe8
    mcr p15,0,r1,c2,c0,0
    @ Buffer uncached RAM writes in region 1. Keep I/O and DTCM unbuffered.
    @ 区域 1 的主存只开写缓冲，I/O 和 DTCM 均不缓冲。
    mov r1,#0xca
    mcr p15,0,r1,c3,c0,0
    ldr r1,=0x100010
    mcr p15,0,r1,c5,c0,3
    ldr r1,=0x11111011
    mcr p15,0,r1,c5,c0,2
    orr r0,r0,#0x1000
    orr r0,r0,#0xd
    mcr p15,0,r0,c1,c0,0
    bx lr

.global clearDecoder
.type clearDecoder, %function
@ Clear the word-aligned model in 32-byte bursts, then any trailing words.
@ 模型按字对齐，每次清空 32 字节，再逐字处理尾部。
clearDecoder:
    push {r4-r9, lr}
    mov r2, #0
    mov r3, #0
    mov r4, #0
    mov r5, #0
    mov r6, #0
    mov r7, #0
    mov r8, #0
    mov r9, #0
    movs ip, r1, lsr #5
    beq .Ltail
.Lclear:
    stmia r0!, {r2-r9}
    subs ip, ip, #1
    bne .Lclear
.Ltail:
    ands r1, r1, #31
    beq .Ldone
.Lword:
    str r2, [r0], #4
    subs r1, r1, #4
    bne .Lword
.Ldone:
    pop {r4-r9, pc}
.size clearDecoder, .-clearDecoder
