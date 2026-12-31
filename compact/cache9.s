.syntax unified
.arm
.text
.global EnableDecoderCache
.type EnableDecoderCache, %function
@ Called after the final SPI byte. The low MiB contains only the immutable
@ archive, decoder scratch and stack. Only this region may hold dirty data.
@ The original ARM9 entry replaces this MPU setup and discards the scratch.
@ SPI 读完后缓存低 1 MiB 内的压缩包、工作区和栈，以及引导程序的只读常量。
@ ARM9 原入口会重新配置 MPU 和 DTCM 并丢弃临时数据。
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
    mcr p15,0,r1,c6,c7,0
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
    orr r0,r0,#0x10000
    mov r1,#0x22
    mcr p15,0,r1,c2,c0,1
    @ Cache reads of constants in the immutable ARM9 bootstrap too.
    @ 引导程序的常量也允许缓存读取，双核共享目标区保持无缓存。
    ldr r1,=0x0236001f
    mcr p15,0,r1,c6,c5,0
    mov r1,#0x28
    mcr p15,0,r1,c2,c0,0
    mov r1,#8
    mcr p15,0,r1,c3,c0,0
    ldr r1,=0x100010
    mcr p15,0,r1,c5,c0,3
    ldr r1,=0x111011
    mcr p15,0,r1,c5,c0,2
    orr r0,r0,#0x1000
    orr r0,r0,#0xd
    mcr p15,0,r0,c1,c0,0
    bx lr
