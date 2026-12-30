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
