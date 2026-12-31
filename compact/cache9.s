.syntax unified
.arm
.text
.global EnableDecoderCache
.type EnableDecoderCache, %function
@ ARM7 has released the first cache-aligned block. Only read verified input.
@ ARM7 已发布首段，后续缓存行须等整包校验通过后才能读取。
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
    mcr p15,0,r1,c6,c6,0
    @ Private stack in the last 32 KB ITCM mirror. / 解码栈放在 ITCM 镜像内。
    ldr r1,=0x0100002f
    mcr p15,0,r1,c6,c7,0
    mov r1,#0x20
    mcr p15,0,r1,c9,c1,1
    ldr r1,=0x04000033  @ I/O
    mcr p15,0,r1,c6,c0,0
    ldr r1,=0x0200002b  @ 4 MiB main RAM, uncached data for both CPUs
    mcr p15,0,r1,c6,c1,0
    ldr r1,=0x02000027  @ low 1 MiB, ARM9 private during expansion
    @ Use region 3. The original startup reprograms it but leaves region 2 alone.
    mcr p15,0,r1,c6,c3,0
    @ Region 4 overrides cached scratch for the private 16 KiB DTCM.
    @ 前 16 KiB 工作区由 DTCM 覆盖，不参与数据缓存和写缓冲。
    ldr r1,=0x0204001b
    mcr p15,0,r1,c6,c4,0
    ldr r1,=0x0204000a
    mcr p15,0,r1,c9,c1,0
    orr r0,r0,#0x50000
    mov r1,#0x22
    mcr p15,0,r1,c2,c0,1
    @ Cache reads of constants in the immutable ARM9 bootstrap too.
    @ 引导程序的常量也允许缓存读取，双核共享目标区保持无缓存。
    ldr r1,=0x0236001f
    mcr p15,0,r1,c6,c5,0
    mov r1,#0x28
    mcr p15,0,r1,c2,c0,0
    mov r1,#0x0a
    mcr p15,0,r1,c3,c0,0
    ldr r1,=0x100010
    mcr p15,0,r1,c5,c0,3
    ldr r1,=0x10111011
    mcr p15,0,r1,c5,c0,2
    orr r0,r0,#0x1000
    orr r0,r0,#0xd
    mcr p15,0,r0,c1,c0,0
    ldr sp,=0x01ff9000
    b decodeBody
