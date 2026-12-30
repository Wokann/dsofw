@ Preserve the resident ABI used by the unmodified P3/P4 programs.
@ 保留原版 P3/P4 所依赖的常驻接口地址，扩展代码由 CRT 单独搬移。

.section .abi_boot_control,text
.thumb
.align 2
#if FW_REGION == KOR
    .space 684
#elif FW_IQUE_VERSION == 2
    .space 644
#else
    .space 628
#endif

#if defined(EXTEND_HOTPLUG)
.section .abi_boot_transfer,text
.thumb
.align 2
    .space 716
.global Arm7OrSharedEventFlags
.type Arm7OrSharedEventFlags,@function
Arm7OrSharedEventFlags:
    ldr r3,TargetArm7OrSharedEventFlags
    bx r3
TargetArm7OrSharedEventFlags: .word ExtendArm7OrSharedEventFlags
    .space 32
#endif

#if defined(EXTEND_HOTPLUG) && FW_REGION == KOR
.section .abi_card_transfer,text
.thumb
.align 2
    .space 884
#endif

#if defined(EXTEND_HOTPLUG) && FW_REGION == KOR
.section .bss,bss
    .space 512
#endif

#if defined(EXTEND_PASSME)
.section .abi_boot_reset,text
.thumb
.align 2
#if FW_REGION == KOR
    .space 248
#elif FW_IQUE_VERSION == 2
    .space 248
#else
    .space 264
#endif
#endif
