.syntax unified
.arm
.section .late, "ax"
.global lateEntry
.type lateEntry, %function
lateEntry:
    b finishCjk
.size lateEntry, .-lateEntry

@ CRC16 for the two word-aligned P5 ranges, little endian. / 两段 P5 按小端整字校验。
@ r0 = seed, r1 = data, r2 = byte count. / 初值、数据、字节数。
.global compactCrc16
.type compactCrc16, %function
compactCrc16:
    push {r4-r7, lr}
    ldr ip, =0x01ff9000
    add r4, ip, #1024
    add r5, r4, #1024
    add r6, r5, #1024
    add r2, r1, r2
.Lcrc:
    ldr r3, [r1], #4
    eor r3, r3, r0
    and r7, r3, #255
    ldr r0, [ip, r7, lsl #2]
    and r7, r3, #0xff00
    ldr r7, [r4, r7, lsr #6]
    and lr, r3, #0xff0000
    ldr lr, [r5, lr, lsr #14]
    eor r0, r0, r7
    mov r3, r3, lsr #24
    ldr r7, [r6, r3, lsl #2]
    eor r0, r0, lr
    cmp r1, r2
    eor r0, r0, r7
    blo .Lcrc
    pop {r4-r7, pc}
.size compactCrc16, .-compactCrc16
.ltorg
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
    @ Map the last 32 KiB of the usual ITCM mirror immediately before DTCM.
    @ 开机先用 ITCM 镜像的最后 32 KiB，再接 DTCM 的 16 KiB。
    ldr r1,=0x0100002f
    mcr p15,0,r1,c6,c2,0
    mov r1,#0x20
    mcr p15,0,r1,c9,c1,1
    mov r1,#0
    mcr p15,0,r1,c6,c7,0
    ldr r1,=0x04000033  @ I/O
    mcr p15,0,r1,c6,c0,0
    ldr r1,=0x0200002b  @ 4 MiB main RAM, uncached data for both CPUs
    mcr p15,0,r1,c6,c1,0
    ldr r1,=0x021c0023  @ 256 KiB archive
    @ Region 3 covers the read-only SPI buffer. / 区域 3 对应只读 SPI 缓冲区。
    mcr p15,0,r1,c6,c3,0
    @ Region 5 covers only the read-only bootstrap and its literal pools.
    @ 区域 5 仅覆盖只读引导程序和常量池，原入口会重设该区域。
    ldr r1,=0x023f6019
    mcr p15,0,r1,c6,c5,0
    @ The next 16 KiB use DTCM without a cache or write buffer.
    @ 工作区接下来的 16 KiB 映射到 DTCM，禁止缓存和写缓冲。
    ldr r1,=0x0200001b
    mcr p15,0,r1,c6,c4,0
    ldr r1,=0x0200000a
    mcr p15,0,r1,c9,c1,0
    orr r0,r0,#0x50000
    mov r1,#0
    mcr p15,0,r1,c6,c6,0
    mov r1,#0x22
    mcr p15,0,r1,c2,c0,1
    mov r1,#0x28
    mcr p15,0,r1,c2,c0,0
    @ Buffer uncached RAM writes in region 1. Keep I/O and DTCM unbuffered.
    @ 区域 1 的主存只开写缓冲，I/O 和 DTCM 均不缓冲。
    mov r1,#0x0a
    mcr p15,0,r1,c3,c0,0
    ldr r1,=0x100010
    mcr p15,0,r1,c5,c0,3
    ldr r1,=0x11111111
    mcr p15,0,r1,c5,c0,2
    orr r0,r0,#0x1000
    orr r0,r0,#0xd
    mcr p15,0,r0,c1,c0,0
    @ Keep hot stack slots out of the main RAM cache. No call returns to the old stack.
    @ 解码循环的栈变量放入 ITCM，后续不再返回旧栈。
    ldr sp,=0x01ff9000
    b decodeEarly

.global clearDecoder
.type clearDecoder, %function
@ Both callers pass a positive multiple of 32 bytes. See the Workspace assertions.
@ 两处调用均传入 32 的正整数倍，见工作区大小断言。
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
    mov ip, r1, lsr #5
.Lclear:
    stmia r0!, {r2-r9}
    subs ip, ip, #1
    bne .Lclear
    pop {r4-r9, pc}
.size clearDecoder, .-clearDecoder

@ Load each block before writing it. P5 can overlap and have a halfword tail.
@ 从高地址向低地址整块读完再写，兼容 P5 重叠搬移和末尾半字。
.global copyBackward
.type copyBackward, %function
copyBackward:
    add r0, r0, r2
    add r1, r1, r2
    push {r4-r8, lr}
    orr ip, r0, r1
    tst ip, #3
    bne 2f
1:
    subs r2, r2, #32
    ldmdbhs r1!, {r3-r8, ip, lr}
    stmdbhs r0!, {r3-r8, ip, lr}
    bhs 1b
    adds r2, r2, #32
2:
    subs r2, r2, #2
    ldrhhs r3, [r1, #-2]!
    strhhs r3, [r0, #-2]!
    bhi 2b
    pop {r4-r8, pc}
.size copyBackward, .-copyBackward
