.include "src/arm7/veneers/calls.inc"
.text

#ifdef VENEER_boot_calls
    ThumbToArm EnableBootIrq, Arm7EnableIrq
    ThumbToArm StartWirelessRuntime, InitWirelessRuntime
#endif

#ifdef VENEER_boot_radio_fill
    ThumbToArm FillRadioParams, Arm7_MIi_CpuClear16
#endif

#ifdef VENEER_arm7_lock_calls
    ThumbToArm Arm7DisableIrqFiq, Arm7DisableIrqFiqReturnPriorMasks
    ThumbToArm Arm7DisableIrq, Arm7DisableIrqReturnPriorMask
    ThumbToArm Arm7SwapLock, Arm7_MI_SwapWord
    ThumbToArm Arm7RestoreIrqFiq, Arm7RestoreIrqFiqMasks
    ThumbToArm Arm7RestoreIrq, Arm7RestoreIrqReturnPriorMask
#endif

#ifdef VENEER_arm7_switch
    ThumbToArm Arm7GetProcessorMode, Arm7ReadProcessorMode
    ThumbToArm SaveThreadContext, Arm7SaveThreadContext
    ThumbToArm LoadThreadContext, Arm7LoadThreadContext
#endif

#ifdef VENEER_arm7_stack
    ThumbToArm PrepareThreadContext, Arm7InitThreadContext
    ThumbToArm FillThreadStack, Arm7_MIi_CpuClear32
#endif

#ifdef VENEER_arm7_divide
    ThumbToArm _s32_div_f, Arm7DivModSigned32
#endif

#ifdef VENEER_alarm_math
    ThumbToArm _ll_udiv, Arm7DivideUnsigned64
    ThumbToArm _ull_mul, Arm7Multiply64
#endif

#ifdef VENEER_sound_shift
    ThumbToArm _ll_ushr, Arm7ShiftRightUnsigned64
    ThumbToArm _ll_shl, Arm7ShiftLeft64
#endif

#ifdef VENEER_sound_multiply
    ThumbToArm MultiplySoundValue, Arm7Multiply64
#endif

#ifdef VENEER_sound_divide
    ThumbToArm DivideSoundValue, Arm7DivideSigned64
#endif

#ifdef VENEER_sound_commands
    ThumbToArm CopySoundState, Arm7_MIi_CpuCopy32
#endif

#ifdef VENEER_rtc_calls
    ThumbToArm SelectRtc, SelectRtcGpio
    ThumbToArm SendRtcCommandByte, SendRtcGpioCommand
    ThumbToArm ReceiveRtcBytes, ReceiveRtcGpioBytes
    ThumbToArm SendRtcBytes, SendRtcGpioBytes
    ThumbToArm DeselectRtc, DeselectRtcGpio
#endif

#ifdef VENEER_arm7_services
    ThumbToArm Arm7FillBytes, Arm7_MI_CpuFill8
#endif

#ifdef VENEER_arm7_udiv
    ThumbToArm _u32_div_f, Arm7DivModUnsigned32
#endif

#ifdef VENEER_lock_id_call
    ThumbToArm GetArm7LockId, Arm7AllocateLockId
#endif

#ifdef VENEER_download_copy_call
    ThumbToArm CopyDownloadWords, PxiStart
#endif
