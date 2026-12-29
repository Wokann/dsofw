.include "include/firmware.inc"

.text
@ 以 ARM946 cache index 遍历并清理整个 D-cache。
@ Cleans the entire ARM946 D-cache by cache index.
.arm
.global CleanEntireDataCacheByIndex
.type CleanEntireDataCacheByIndex,@function
CleanEntireDataCacheByIndex:
	mov r1,#0x0
CleanCacheWay:
	mov r0,#0x0
CleanCacheSet:
	orr r2,r1,r0
	mcr p15,0x0,r2,c7,c10,0x2
	add r0,r0,#0x20
	cmp r0,#0x400
	blt CleanCacheSet
	add r1,r1,#0x40000000
	cmp r1,#0x0
	bne CleanCacheWay
	bx lr

@ 以 ARM946 cache index 遍历，清理并失效整个 D-cache。
@ Cleans and invalidates the entire ARM946 D-cache by cache index.
.global CleanAndInvalidateEntireDataCacheByIndex
.type CleanAndInvalidateEntireDataCacheByIndex,@function
CleanAndInvalidateEntireDataCacheByIndex:
	mov r1,#0x0
FlushCacheWay:
	mov r0,#0x0
FlushCacheSet:
	orr r2,r1,r0
	mcr p15,0x0,r2,c7,c14,0x2
	add r0,r0,#0x20
	cmp r0,#0x400
	blt FlushCacheSet
	add r1,r1,#0x40000000
	cmp r1,#0x0
	bne FlushCacheWay
	bx lr

@ 按 ARM946 32 字节 cache line 失效指定的 D-cache 地址范围。
@ Invalidates a D-cache range in ARM946 32-byte cache-line units.
.global InvalidateDataCacheRange
.type InvalidateDataCacheRange,@function
InvalidateDataCacheRange:
	add r1,r1,r0
	bic r0,r0,#0x1f
InvalidateCacheLine:
	mcr p15,0x0,r0,c7,c6,0x1
	add r0,r0,#0x20
	cmp r0,r1
	blt InvalidateCacheLine
	bx lr

@ 按 ARM946 32 字节 cache line 清理指定的 D-cache 地址范围。
@ Cleans a D-cache range in ARM946 32-byte cache-line units.
.global CleanDataCacheRange
.type CleanDataCacheRange,@function
CleanDataCacheRange:
	add r1,r1,r0
	bic r0,r0,#0x1f
CleanCacheLine:
	mcr p15,0x0,r0,c7,c10,0x1
	add r0,r0,#0x20
	cmp r0,r1
	blt CleanCacheLine
	bx lr

@ 按 ARM946 32 字节 cache line 清理并失效指定的 D-cache 地址范围。
@ Cleans and invalidates a D-cache range in ARM946 32-byte cache-line units.
.global CleanAndInvalidateDataCacheRange
.type CleanAndInvalidateDataCacheRange,@function
CleanAndInvalidateDataCacheRange:
	add r1,r1,r0
	bic r0,r0,#0x1f
FlushCacheLine:
	mcr p15,0x0,r0,c7,c14,0x1
	add r0,r0,#0x20
	cmp r0,r1
	blt FlushCacheLine
	bx lr
@ 排空 ARM946 写缓冲区，确保先前存储操作完成。
@ Drains the ARM946 write buffer so prior stores complete.
.global DrainWriteBuffer
.type DrainWriteBuffer,@function
DrainWriteBuffer:
	mov r0,#0x0
	mcr p15,0x0,r0,c7,c10,0x4
	bx lr
