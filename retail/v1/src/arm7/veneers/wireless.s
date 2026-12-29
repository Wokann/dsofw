.include "src/arm7/veneers/calls.inc"
.text

#ifdef VENEER_wl_driver_calls
    ThumbToArm ClearWlDevice, Arm7_MIi_CpuClearFast
    ThumbToArm AllocateWlLockId, Arm7AllocateLockId
    ThumbToArm DivideWlPeerBytes, Arm7DivModUnsigned32
#endif

#ifdef VENEER_wl_irq
    ThumbToThumb DisableWlIrqs, Arm7DisableIrqMask
    ThumbToThumb EnableWlIrqs, Arm7EnableIrqMask
#endif

#ifdef VENEER_wl_task_call
    ThumbToThumb RunWlTask, __call_via_r0
#endif

#ifdef VENEER_wl_timeout_div
    ThumbToArm WlTimeoutDivide, Arm7DivModUnsigned32
#endif

#ifdef VENEER_wl_periodic_call
    ThumbToThumb ReadWlTick, Arm7GetTick
    ThumbToThumb SetWlPeriodicAlarm, Arm7SetPeriodicAlarm
#endif

#ifdef VENEER_wl_wait_us_div
    ThumbToArm WlWaitDivideUs, Arm7DivModUnsigned32
#endif

#ifdef VENEER_wl_wait_ms_div
    ThumbToArm WlWaitDivideMs, Arm7DivModSigned32
#endif

#ifdef VENEER_wl_alarm_ready
    ThumbToThumb WlAlarmsReady, Arm7AlarmsReady
#endif

#ifdef VENEER_wl_rf_div
    ThumbToArm DivideWlRfWidth, Arm7DivModSigned32
#endif

#ifdef VENEER_wl_radio_fill
    ThumbToArm FillWlRadioParams, Arm7_MIi_CpuClear16
#endif

#ifdef VENEER_wl_activity_math
    ThumbToArm DivideWlStartTime, Arm7DivideUnsigned64
    ThumbToArm MultiplyWlStartTime, Arm7Multiply64
#endif

#ifdef VENEER_wl_counter_fill
    ThumbToArm FillWlCounters, Arm7_MIi_CpuClear32
#endif

#ifdef VENEER_wl_game_copy
    ThumbToArm CopyWlGameInfo, Arm7_MIi_CpuCopy16
#endif

#ifdef VENEER_wl_game_init_copy
    ThumbToArm CopyInitialWlGameInfo, Arm7_MIi_CpuCopy16
#endif

#ifdef VENEER_wl_lifetime_div
    ThumbToArm DivideWlLifetime, Arm7DivModUnsigned32
#endif

#ifdef VENEER_wl_link_fill
    ThumbToArm ClearWlSettings, Arm7_MIi_CpuClear16
    ThumbToArm ClearWlLink, Arm7_MIi_CpuClear16
#endif

#ifdef VENEER_wl_irq_install
    ThumbToThumb SetWlIrqHandler, Arm7SetIrqHandlers
#endif

#ifdef VENEER_wl_rx_div
    ThumbToArm DivideWlRxEnd, Arm7DivModSigned32
    ThumbToArm DivideWlRxBegin, Arm7DivModSigned32
#endif

#ifdef VENEER_wl_callback
    ThumbToThumb RadioCallViaR2, __call_via_r2
#endif

#ifdef VENEER_wl_peer_fill
    ThumbToArm ClearWlPeer, Arm7_MIi_CpuClear16
#endif

#ifdef VENEER_wl_reset_fill
    ThumbToArm ResetWlPeer, Arm7_MIi_CpuClear16
#endif

#ifdef VENEER_wl_table_fill
    ThumbToArm ClearWlPeerTable, Arm7_MIi_CpuClear16
    ThumbToArm ClearWlPeerMasks, Arm7_MIi_CpuClear16
#endif

#ifdef VENEER_wl_management_clear
    ThumbToArm ClearWlManagement, Arm7_MIi_CpuClear16
#endif

#ifdef VENEER_wl_event_copy
    ThumbToArm DivideWlEventLength, Arm7DivModSigned32
    ThumbToArm CopyWlEventData, Arm7_MIi_CpuCopy16
#endif

#ifdef VENEER_wl_requests
    ThumbToArm DivideWlSamples, Arm7DivModUnsigned32
#endif

#ifdef VENEER_wl_management_commands
    ThumbToArm WlScanDivide, Arm7DivModSigned32
#endif

#ifdef VENEER_wl_game_info_div
    ThumbToArm WlGameInfoDivide, Arm7DivModSigned32
#endif

#ifdef VENEER_wl_test_fill
    ThumbToArm FillWlTestHeader, Arm7_MIi_CpuClear16
#endif

#ifdef VENEER_wl_counter_copy
    ThumbToArm CopyWlCounters, Arm7_MIi_CpuCopy32
#endif

#ifdef VENEER_wl_version_copy
    ThumbToArm CopyWlVersion, Arm7_MIi_CpuCopy16
#endif

#ifdef VENEER_wl_poll_helpers
    ThumbToArm DivideWlCommandTime, Arm7DivModUnsigned32
    ThumbToArm LockWlCommand, Arm7DisableIrqReturnPriorMask
    ThumbToArm UnlockWlCommand, Arm7RestoreIrqReturnPriorMask
    ThumbToArm LockWlScheduledCommand, Arm7DisableIrqReturnPriorMask
    ThumbToArm DivideWlElapsedTime, Arm7DivModUnsigned32
    ThumbToArm UnlockWlScheduledCommand, Arm7RestoreIrqReturnPriorMask
    ThumbToArm UnlockWlLateCommand, Arm7RestoreIrqReturnPriorMask
#endif

#ifdef VENEER_wl_tx_init_helpers
    ThumbToArm ClearWlTxState, Arm7_MIi_CpuClear32
    ThumbToArm ClearWlHostTemplate, Arm7_MIi_CpuClear32
    ThumbToArm ClearWlClientTemplate, Arm7_MIi_CpuClear32
    ThumbToArm ClearWlDirectTemplate, Arm7_MIi_CpuClear32
#endif

#ifdef VENEER_wl_copy_deauth
    ThumbToArm CopyDeauthenticationHeader, Arm7_MIi_CpuCopy32
#endif

#ifdef VENEER_wl_copy_auth
    ThumbToArm CopyAuthenticationHeader, Arm7_MIi_CpuCopy32
#endif

#ifdef VENEER_wl_copy_probe_response
    ThumbToArm CopyProbeResponseHeader, Arm7_MIi_CpuCopy32
#endif

#ifdef VENEER_wl_copy_probe_request
    ThumbToArm CopyProbeRequestHeader, Arm7_MIi_CpuCopy32
#endif

#ifdef VENEER_wl_copy_reassoc_response
    ThumbToArm CopyReassociationResponseHeader, Arm7_MIi_CpuCopy32
#endif

#ifdef VENEER_wl_copy_assoc_response
    ThumbToArm CopyAssociationResponseHeader, Arm7_MIi_CpuCopy32
#endif

#ifdef VENEER_wl_copy_assoc_request
    ThumbToArm CopyAssociationRequestHeader, Arm7_MIi_CpuCopy32
#endif

#ifdef VENEER_wl_copy_disassoc
    ThumbToArm CopyDisassociationHeader, Arm7_MIi_CpuCopy32
#endif

#ifdef VENEER_wl_rx_helpers
    ThumbToArm ClearWlRxState, Arm7_MIi_CpuClear32
    ThumbToArm DivideWlRxAddress, Arm7DivModSigned32
#endif

#ifdef VENEER_wl_fragment_calls
    ThumbToArm CopyWlFragment, Arm7_MIi_CpuCopy16
    ThumbToArm CountWlFragments, Arm7DivModSigned32
#endif

#ifdef VENEER_wl_reassembly_calls
    ThumbToArm CountWlRetryFragments, Arm7DivModSigned32
    ThumbToArm CopyWlRetryData, Arm7_MIi_CpuCopy16
    ThumbToArm CopyWlFragmentKey, Arm7_MIi_CpuCopy16
    ThumbToArm CopyWlFirstFrame, Arm7_MIi_CpuCopy16
    ThumbToThumb WaitWlFragmentDma, Arm7WaitDma
    ThumbToArm CountWlFirstFragments, Arm7DivModSigned32
    ThumbToArm WlFragmentSize, Arm7DivModUnsigned32
#endif

#ifdef VENEER_wl_management_div
    ThumbToArm WlManagementFragmentCount, Arm7DivModSigned32
#endif

#ifdef VENEER_wl_auth_copy
    ThumbToArm CopyWlAuthBody, Arm7_MIi_CpuCopy16
#endif

#ifdef VENEER_wl_scan_clear
    ThumbToArm ClearWlScanHeader, Arm7_MIi_CpuClear16
    ThumbToArm ClearWlScanElements, Arm7_MIi_CpuClear32
#endif

#ifdef VENEER_wl_probe_clear
    ThumbToArm ClearWlProbeElements, Arm7_MIi_CpuClear32
#endif

#ifdef VENEER_wl_reassoc_clear
    ThumbToArm ClearWlReassociationElements, Arm7_MIi_CpuClear32
#endif

#ifdef VENEER_wl_assoc_clear
    ThumbToArm ClearWlAssociationElements, Arm7_MIi_CpuClear32
#endif

#ifdef VENEER_wl_beacon_helpers
    ThumbToArm ClearWlBeaconElements, Arm7_MIi_CpuClear32
    ThumbToArm CopyWlOddGameInfo, Arm7_MIi_CpuCopy16
    ThumbToArm CopyWlEvenGameInfo, Arm7_MIi_CpuCopy16
    ThumbToArm DivideWlBeaconTime, Arm7DivideUnsigned64
    ThumbToArm MultiplyWlBeaconTime, Arm7Multiply64
    ThumbToArm LockWlBeaconClock, Arm7DisableIrqReturnPriorMask
    ThumbToArm UnlockWlBeaconClock, Arm7RestoreIrqReturnPriorMask
#endif

#ifdef VENEER_wl_child_copy
    ThumbToArm CopyWlChildFrame, Arm7_MIi_CpuCopy16
#endif

#ifdef VENEER_wl_data_div
    ThumbToArm WlDataFragmentCount, Arm7DivModSigned32
#endif

#ifdef VENEER_wl_beacon_fill
    ThumbToArm FillWlBeaconTable, Arm7_MIi_CpuClear16
#endif

#ifdef VENEER_wl_beacon_entry_fill
    ThumbToArm FillWlBeaconEntry, Arm7_MIi_CpuClear16
#endif

#ifdef VENEER_wl_flash_calls
    ThumbToThumb WlLockSpi, LockSpi
    ThumbToThumb WlReadFlash, Arm7ReadFlash
    ThumbToThumb WlUnlockSpi, UnlockSpi
#endif

#ifdef VENEER_wl_status_call
    ThumbToThumb WlReadFlashStatus, ReadFlashStatus
#endif

#ifdef VENEER_wl_irq11_call
    ThumbToThumb CallWlIrq11, OnWlIrq11
#endif

#ifdef VENEER_wl_counter_call
    ThumbToThumb CallWlCounters, AccumulateWlCounters
#endif

#ifdef VENEER_wl_rx_data_call
    ThumbToThumb CallWlRxData, ReadWlRxData
#endif

#ifdef VENEER_wl_rx_error_call
    ThumbToThumb CallWlRxError, FlagWlError
#endif

#ifdef VENEER_wl_rx_handlers
    ThumbToThumb ReceiveWlBeacon, HandleWlBeacon
    ThumbToThumb ReceiveWlFrame118, HandleWlFrame118
    ThumbToThumb ReceiveWlFrame228, HandleWlFrame228
    ThumbToThumb ReceiveWlFrame218, HandleWlFrame218
#endif

#ifdef VENEER_wl_tx_power_call
    ThumbToThumb RequestWlTxPowerDown, SetWlTxPowerDown
#endif

#ifdef VENEER_wl_resume_calls
    ThumbToThumb StartWlGroupTxFromRing, StartWlGroupTx
    ThumbToThumb StartWlTxFromRing, StartWlTx
#endif

#ifdef VENEER_wl_beacon_calls
    ThumbToThumb UpdateWlBeaconGameInfo, RefreshWlBeaconGameInfo
    ThumbToThumb CallWlBeaconSent, ReportWlBeaconSent
#endif

#ifdef VENEER_wl_stop_calls
    ThumbToThumb StopWlMaintenanceFromStop, StopWlMaintenance
    ThumbToThumb CancelWlTimeoutFromStop, CancelWlTimeout
    ThumbToThumb StopWlBeaconTxFromStop, StopWlBeaconTx
    ThumbToThumb CancelAllWlTxFromStop, CancelAllWlTx
    ThumbToThumb ResetWlBuffersFromStop, ResetWlBuffers
#endif

#ifdef VENEER_wl_stop_activity
    ThumbToThumb StopWlActivityVeneer, StopWlActivity
#endif

#ifdef VENEER_wl_change_state
    ThumbToThumb ChangeWlStateVeneer, ChangeWlState
#endif

#ifdef VENEER_wl_state_calls
    ThumbToThumb PowerDownWlRadioFromState, PowerDownWlRadio
    ThumbToThumb SetWlPowerForceFromState, SetWlPowerForce
    ThumbToThumb PowerUpWlRadioFromState, PowerUpWlRadio
    ThumbToThumb EnableWlTxPowerFromState, EnableWlTxPower
    ThumbToThumb StartWlMaintenanceFromState, StartWlMaintenance
#endif

#ifdef VENEER_wl_slot_timeout
    ThumbToThumb SetWlSlot3Timeout, SetWlTimeoutUs
#endif

#ifdef VENEER_wl_reset_slot
    ThumbToThumb ResetWlTxSlotVeneer, ResetWlTxSlot
#endif

#ifdef VENEER_wl_rx_clear
    ThumbToArm ClearWlRxState, Arm7_MIi_CpuClear32
#endif

#ifdef VENEER_wl_reply_slot
    ThumbToThumb CheckWlReplySlotVeneer, CheckWlReplySlot
#endif

#ifdef VENEER_wl_check_buffers
    ThumbToThumb CheckWlTxBuffersVeneer, CheckWlTxBuffers
#endif

#ifdef VENEER_wl_frame_test_call
    ThumbToThumb ContinueWlFrameTestVeneer, ContinueWlFrameTest
#endif

#ifdef VENEER_wl_apply_reply
    ThumbToThumb ApplyWlReplyVeneer, ApplyWlReply
#endif

#ifdef VENEER_wl_beacon_write
    ThumbToThumb WriteWlByteVeneer, WriteWlByte
#endif

#ifdef VENEER_wl_sync_power
    ThumbToThumb SetWlPowerStateVeneer, SetWlPowerState
#endif

#ifdef VENEER_wl_tx_setup
    ThumbToArm ClearWlTxState, Arm7_MIi_CpuClear32
    ThumbToThumb BuildWlBeaconVeneer, BuildWlBeacon
#endif

#ifdef VENEER_wl_activity_setup
    ThumbToThumb SetWlRandomParamsVeneer, SetWlRandomParams
    ThumbToThumb ResetWlPeersVeneer, ResetWlPeers
    ThumbToThumb ClearWlBeaconsVeneer, ClearWlBeacons
    ThumbToArm DivideWlStartTime, Arm7DivideUnsigned64
    ThumbToArm MultiplyWlStartTime, Arm7Multiply64
    ThumbToThumb StartWlBeaconTxVeneer, StartWlBeaconTx
#endif

#ifdef VENEER_wl_wait_rf
    ThumbToThumb WaitWlRfReadyVeneer, WaitWlRfReady
#endif

#ifdef VENEER_wl_move_call
    ThumbToThumb MoveWlMessageVeneer, MoveWlMessage
#endif

#ifdef VENEER_wl_remove_call
    ThumbToThumb RemoveWlMessageVeneer, RemoveWlMessage
#endif

#ifdef VENEER_wl_start_activity_call
    ThumbToThumb StartWlActivity, StartWlActivityCore
#endif

#ifdef VENEER_wl_header_clear
    ThumbToArm ClearWlTxHeader, Arm7_MIi_CpuClear16
#endif

#ifdef VENEER_wl_tx_callback
    ThumbToThumb RadioCallViaR2, __call_via_r2
#endif

#ifdef VENEER_wl_slot3_finish
    ThumbToThumb FinishWlTxSlot3Veneer, FinishWlTxSlot3
#endif

#ifdef VENEER_wl_enqueue
    ThumbToThumb ScheduleWlTaskVeneer, ScheduleWlTask
#endif

#ifdef VENEER_wl_drain
    ThumbToThumb NextWlMessageVeneer, NextWlMessage
    ThumbToThumb FreeWlMessageVeneer, FreeWlMessage
#endif

#ifdef VENEER_wl_allocate
    ThumbToThumb AllocWlMessageVeneer, AllocWlMessage
#endif

#ifdef VENEER_wl_thread_exit
    ThumbToThumb ExitWlThreadVeneer, Arm7ExitThread
#endif

#ifdef VENEER_wl_dequeue
    ThumbToThumb PopWlTaskVeneer, PopWlTask
#endif

#ifdef VENEER_wl_reply_irq
    ThumbToThumb DisableWlIrqsVeneer, Arm7DisableIrqMask
    ThumbToThumb EnableWlIrqsVeneer, Arm7EnableIrqMask
    ThumbToThumb SendWlReplyVeneer, SendWlReply
#endif

#ifdef VENEER_wl_task_callback
    ThumbToThumb WlCallViaR5, __call_via_r5
#endif

#ifdef VENEER_wl_flash_end
    ThumbToThumb WlSendFlashFF, SendFlashFF
#endif
