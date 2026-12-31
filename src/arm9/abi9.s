@ Preserve the resident ABI used by the unmodified P3/P4 programs.
@ 保留原版 P3/P4 所依赖的常驻接口地址，扩展代码由 CRT 单独搬移。

.section .abi_main,text
.thumb
.align 2
#if FW_REGION == KOR
    .space 548
#elif FW_IQUE_VERSION == 2
    .space 512
#else
    .space 424
#endif
.global SignalVBlank
.type SignalVBlank,@function
SignalVBlank:
    ldr r3,TargetSignalVBlank
    bx r3
TargetSignalVBlank: .word ExtendSignalVBlank
    .space 16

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
#elif FW_IQUE_VERSION == 2
    .space 2172-24
#else
    .space 2204-24
#endif

#if defined(EXTEND_HOTPLUG)
.section .abi_boot_setup,text
.thumb
.align 2
#if FW_REGION == KOR
    .space 1696
#elif FW_IQUE_VERSION == 2
    .space 1692
#else
    .space 1692
#endif
#endif

#if defined(EXTEND_HOTPLUG)
.section .abi_lid,text
.thumb
.align 2
.global SetLidOpenedCallback
.type SetLidOpenedCallback,@function
SetLidOpenedCallback:
    ldr r3,TargetSetLidOpenedCallback
    bx r3
TargetSetLidOpenedCallback: .word ExtendSetLidOpenedCallback
    .space 4
.global SetAfterSleepCallback
.type SetAfterSleepCallback,@function
SetAfterSleepCallback:
    ldr r3,TargetSetAfterSleepCallback
    bx r3
TargetSetAfterSleepCallback: .word ExtendSetAfterSleepCallback
    .space 4
.global SetBeforeSleepCallback
.type SetBeforeSleepCallback,@function
SetBeforeSleepCallback:
    ldr r3,TargetSetBeforeSleepCallback
    bx r3
TargetSetBeforeSleepCallback: .word ExtendSetBeforeSleepCallback
#if FW_REGION == KOR
    .space 812
#elif FW_IQUE_VERSION == 2
    .space 812
#else
    .space 796
#endif
#endif

#if defined(EXTEND_HOTPLUG) || defined(EXTEND_BACKLIGHT5) || defined(EXTEND_PASSME)
.section .abi_menu_draw,text
.thumb
.align 2
#if FW_REGION == KOR
    .space 736
#elif FW_IQUE_VERSION == 2
    .space 736
#else
    .space 756
#endif
#endif

#if defined(EXTEND_HOTPLUG) || defined(EXTEND_PASSME)
.section .abi_slot2,text
.thumb
.align 2
    .space 600
#endif

#if defined(EXTEND_HOTPLUG)
.section .abi_slot1,text
.thumb
.align 2
    .space 544
#endif

#if defined(EXTEND_HOTPLUG) || defined(EXTEND_BACKLIGHT5) || defined(EXTEND_RSAPATCH)
.section .abi_boot_info,text
.thumb
.align 2
#ifdef USG
    .space 272
.global RestoreBacklight
.type RestoreBacklight,@function
RestoreBacklight:
    ldr r3,TargetRestoreBacklight
    bx r3
TargetRestoreBacklight: .word ExtendRestoreBacklight
#endif
#if FW_REGION == KOR
    .space 368
#elif FW_IQUE_VERSION == 2
    .space 304
#else
    .space 544
#endif
.global MatchesBiosLogo
.type MatchesBiosLogo,@function
MatchesBiosLogo:
    ldr r3,TargetMatchesBiosLogo
    bx r3
TargetMatchesBiosLogo: .word ExtendMatchesBiosLogo
#if FW_REGION == KOR
    .space 672
#elif FW_IQUE_VERSION == 2
    .space 656
#else
    .space 500
#endif
.global IsValidRtcTime
.type IsValidRtcTime,@function
IsValidRtcTime:
    ldr r3,TargetIsValidRtcTime
    bx r3
TargetIsValidRtcTime: .word ExtendIsValidRtcTime
    .space 20
.global IsValidRtcDate
.type IsValidRtcDate,@function
IsValidRtcDate:
    ldr r3,TargetIsValidRtcDate
    bx r3
TargetIsValidRtcDate: .word ExtendIsValidRtcDate
#if FW_REGION == KOR
    .space 316
#elif FW_IQUE_VERSION == 2
    .space 280
#else
    .space 268
#endif
#endif

#if defined(EXTEND_HOTPLUG) || defined(EXTEND_PASSME)
.section .abi_boot_launch,text
.thumb
.align 2
    .space 1036
#endif

#if defined(EXTEND_HOTPLUG)
.section .bss,bss
    .space 12
#endif

#if defined(EXTEND_PASSME)
.section .abi_handoff,text
.thumb
.align 2
#if FW_REGION == KOR
    .space 380
#elif FW_IQUE_VERSION == 2
    .space 364
#else
    .space 364
#endif
#endif

#if defined(EXTEND_PASSME)
.section .abi_messages,data
#if FW_REGION == KOR
    .space 368
#elif FW_IQUE_VERSION == 2
    .space 364
#else
    .space 364
#endif
#endif

#if defined(EXTEND_BACKLIGHT5)
.section .abi_power,text
.thumb
.align 2
    .space 404
.global RequestPowerOff
.type RequestPowerOff,@function
RequestPowerOff:
    ldr r3,TargetRequestPowerOff
    bx r3
TargetRequestPowerOff: .word ExtendRequestPowerOff
#ifdef NTR
    .space 40
.global SetBacklight
.type SetBacklight,@function
SetBacklight:
    ldr r3,TargetSetBacklight
    bx r3
TargetSetBacklight: .word ExtendSetBacklight
    .space 916
#else
    .space 1088
#endif
#endif
