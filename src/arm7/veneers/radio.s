.include "src/arm7/veneers/calls.inc"
.text

#ifdef VENEER_radio_heap_calls
    ArmToThumb WirelessHeapGetHigh, Arm7GetArenaHigh
    ArmToThumb WirelessHeapGetLow, Arm7GetArenaLow
    ArmToThumb WirelessHeapInitArena, Arm7InitHeapArena
    ArmToThumb WirelessHeapSetLow, Arm7SetArenaLow
    ArmToThumb WirelessHeapReadHigh, Arm7GetArenaHigh
    ArmToThumb WirelessHeapReadLow, Arm7GetArenaLow
    ArmToThumb WirelessHeapCreate, Arm7CreateHeap
    ArmToThumb WirelessHeapHalt, Arm7HaltUntilReset
    ArmToThumb WirelessHeapSelect, Arm7SetCurrentHeap
#endif

#ifdef VENEER_radio_start_calls
    ArmToThumb RadioCpuFastSet, Arm7SwiCpuFastSet
    ArmToThumb RadioStartThreads, StartRadioThreads
    ArmToThumb RadioSetEventFlags, Arm7OrSharedEventFlags
#endif

#ifdef VENEER_radio_reply_calls
    ThumbToThumb BeginRadioReply, AcquireRadioReply
    ThumbToThumb SendRadioReply, PostRadioReply
#endif

#ifdef VENEER_radio_signal_math
    ThumbToArm DivideRadioSignal, Arm7DivModUnsigned32
#endif

#ifdef VENEER_radio_channel_math
    ThumbToArm DivideChannelRange, Arm7DivModSigned32
    ThumbToArm DivideChannelStep, Arm7DivModSigned32
#endif

#ifdef VENEER_radio_setup
    ThumbToArm ClearRadioOptions, Arm7_MIi_CpuClear16
    ThumbToThumb CopyRadioPayload, Arm7DmaCopy16
    ThumbToArm ClearRadioSettings, Arm7_MIi_CpuClear16
    ThumbToArm FillRadioSettings, Arm7_MIi_CpuClear16
#endif

#ifdef VENEER_radio_send_v3
    ThumbToThumb RadioSendMessageVeneer, Arm7SendMessage
#endif

#ifdef VENEER_radio_send
    ThumbToThumb RadioSendMessage, Arm7SendMessage
#endif

#ifdef VENEER_radio_receive
    ThumbToThumb RadioReceiveMessage, Arm7ReceiveMessage
    ThumbToThumb ShutdownRadioSound, PowerDownSound
    ThumbToThumb HaltRadioProcessor, Arm7HaltUntilReset
#endif

#ifdef VENEER_radio_thread_calls
    ThumbToThumb RadioInitQueue, Arm7InitMessageQueue
    ThumbToThumb RadioInitMutex, Arm7InitMutex
    ThumbToThumb RadioCreateThread, Arm7CreateThread
    ThumbToThumb RadioWakeThread, Arm7WakeThread
    ThumbToThumb RadioInitPxi, Arm7InitPxi
    ThumbToThumb RadioSetPxiCallback, Arm7SetPxiReceiveCallback
#endif

#ifdef VENEER_radio_peer_calls
    ThumbToArm CopyStationAddress, Arm7_MIi_CpuCopy16
    ThumbToArm FillPeerSequences, Arm7_MIi_CpuClear16
    ThumbToArm CopyPeerSsid, Arm7_MI_CpuCopy8
#endif

#ifdef VENEER_radio_events
    ThumbToArm DisableRadioAckIrq, Arm7DisableIrqReturnPriorMask
    ThumbToArm RestoreIdleAckIrq, Arm7RestoreIrqReturnPriorMask
    ThumbToThumb CancelRadioAckAlarm, Arm7CancelAlarm
    ThumbToArm RestoreRadioAckIrq, Arm7RestoreIrqReturnPriorMask
#endif

#ifdef VENEER_radio_alarm_alloc
    ThumbToThumb AllocateRadioEvent, Arm7AllocFromHeap
#endif

#ifdef VENEER_radio_child_calls
    ThumbToArm DisableRadioReceiveIrq, Arm7DisableIrqReturnPriorMask
    ThumbToArm DivideRadioTicks, Arm7DivModSigned32
    ThumbToArm DivideRadioMillis, Arm7DivModSigned32
    ThumbToThumb SetRadioAckAlarm, Arm7SetAlarm
    ThumbToArm RestoreRadioReceiveIrq, Arm7RestoreIrqReturnPriorMask
    ThumbToThumb WaitForRadioReply, WaitRadioReplyAck
#endif

#ifdef VENEER_radio_batch_calls
    ThumbToArm DisableRadioBatchIrq, Arm7DisableIrqReturnPriorMask
    ThumbToArm RestoreRadioBatchIrq, Arm7RestoreIrqReturnPriorMask
#endif

#ifdef VENEER_radio_event_calls
    ThumbToArm DisableRadioEventIrq, Arm7DisableIrqReturnPriorMask
    ThumbToThumb FreeRadioHeapBlock, Arm7FreeToHeap
    ThumbToArm RestoreRadioEventIrq, Arm7RestoreIrqReturnPriorMask
#endif

#ifdef VENEER_radio_indirect
    ThumbToThumb RadioCallViaR1, __call_via_r1
#endif

#ifdef VENEER_driver_query_calls
    ThumbToArm RadioDivide, Arm7DivModSigned32
    ThumbToArm RadioCopy16, Arm7_MIi_CpuCopy16
#endif

#ifdef VENEER_driver_frame_copy
    ThumbToArm RadioCopyPayload16, Arm7_MIi_CpuCopy16
#endif

#ifdef VENEER_driver_start_calls
    ThumbToArm DivideGameInfoSize, Arm7DivModSigned32
    ThumbToArm CopyParentSsid, Arm7_MIi_CpuCopy16
    ThumbToArm CopyParentGameInfo, Arm7_MIi_CpuCopy16
#endif

#ifdef VENEER_driver_associate_copy
    ThumbToArm CopyAssociationAddress, Arm7_MIi_CpuCopy16
#endif

#ifdef VENEER_driver_disconnect_copy
    ThumbToArm CopyDisconnectAddress, Arm7_MIi_CpuCopy16
#endif

#ifdef VENEER_driver_auth_copy
    ThumbToArm CopyAuthAddress, Arm7_MIi_CpuCopy16
#endif

#ifdef VENEER_driver_join_copy
    ThumbToArm CopyJoinDescriptor, Arm7_MIi_CpuCopy16
#endif

#ifdef VENEER_driver_scan_copy
    ThumbToArm CopyScanBssid, Arm7_MIi_CpuCopy16
    ThumbToArm CopyScanSsid, Arm7_MIi_CpuCopy16
    ThumbToArm CopyScanChannels, Arm7_MIi_CpuCopy16
#endif

#ifdef VENEER_radio_led
    ThumbToThumb RadioSetLedPattern, SetLedPattern
#endif

#ifdef VENEER_radio_parent_calls
    ThumbToArm ClearParentGameInfo, Arm7_MIi_CpuClear16
    ThumbToArm ClearParentSsid, Arm7_MIi_CpuClear16
#endif

#ifdef VENEER_radio_scan_calls
    ThumbToArm FillScanSsid, Arm7_MIi_CpuClear16
    ThumbToArm ClearScanChannels, Arm7_MI_CpuFill8
    ThumbToThumb ClearScanResult, Arm7DmaFill16
#endif

#ifdef VENEER_wireless
    ThumbToArm CopyConnectionSsid, Arm7_MI_CpuCopy8
    ThumbToArm FillConnectionSequences, Arm7_MIi_CpuClear16
#endif

#ifdef VENEER_radio_transfer_irq
    ThumbToArm DisableTransferIrq, Arm7DisableIrqReturnPriorMask
    ThumbToArm RestoreTransferIrq, Arm7RestoreIrqReturnPriorMask
#endif

#ifdef VENEER_radio_fill
    ThumbToArm FillRadioBytes, Arm7_MI_CpuFill8
#endif

#ifdef VENEER_radio_scheduler
    ThumbToArm CopyRadioCounters, Arm7_MIi_CpuCopy16
#endif

#ifdef VENEER_radio_scanline_call
    ThumbToThumb SetRadioScanline, Arm7SetScanlineAlarm
#endif

#ifdef VENEER_radio_alarm_create
    ThumbToThumb CreateRadioScanline, Arm7CreateScanlineAlarm
#endif

#ifdef VENEER_radio_tick_irq
    ThumbToArm DisableParentSendIrq, Arm7DisableIrqReturnPriorMask
    ThumbToArm RestoreParentSendIrq, Arm7RestoreIrqReturnPriorMask
    ThumbToArm DisableChildSendIrq, Arm7DisableIrqReturnPriorMask
    ThumbToArm RestoreChildSendIrq, Arm7RestoreIrqReturnPriorMask
#endif

#ifdef VENEER_radio_frame_math
    ThumbToArm DivideFrameTime, Arm7DivModSigned32
#endif

#ifdef VENEER_radio_deadline_math
    ThumbToArm DivideNextFrameTime, Arm7DivModSigned32
    ThumbToArm DivideCurrentFrameTime, Arm7DivModSigned32
#endif

#ifdef VENEER_radio_locks
    ThumbToThumb LockRadioQueue, Arm7LockMutex
    ThumbToThumb UnlockRadioQueue, Arm7UnlockMutex
#endif

#ifdef VENEER_radio_station
    ThumbToArm FillRadio16, Arm7_MIi_CpuClear16
#endif

#ifdef VENEER_radio_station_copy
    ThumbToArm CopyStationRequest, Arm7_MIi_CpuCopy16
#endif

#ifdef VENEER_radio_state_calls
    ThumbToArm FillRadioTransferArea, Arm7_MIi_CpuClear16
    ThumbToThumb CreateRadioAlarm, Arm7CreateAlarm
#endif

#ifdef VENEER_driver_info_copy
    ThumbToArm CopyDriverInfo, Arm7_MIi_CpuCopy16
#endif

#ifdef VENEER_radio_power_irq
    ThumbToArm DisableRadioIrq, Arm7DisableIrqReturnPriorMask
    ThumbToArm RestoreRadioIrq, Arm7RestoreIrqReturnPriorMask
#endif
