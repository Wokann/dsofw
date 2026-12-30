@ Preserve the resident ABI used by the unmodified P3/P4 programs.
@ 保留原版 P3/P4 所依赖的常驻接口地址，扩展代码由 CRT 单独搬移。

.section .abi_boot_menu,text
.arm
.align 2
@ The extension now contains instructions in cacheable main RAM.
@ 扩展代码搬到可缓存主内存后，写回数据并刷新取指缓存再执行。
.global InitializeResidentCode
.type InitializeResidentCode,@function
InitializeResidentCode:
    mov r8,lr
    bl Arm9InitializeDataAndBss
    bl CleanAndInvalidateEntireDataCacheByIndex
    mcr p15,0,r0,c7,c10,4
    mcr p15,0,r0,c7,c5,0
    bx r8
#if FW_REGION == KOR
    .space 2168-24
#else
    .space 2172-24
#endif
