#ifndef WL_DRIVER_CALLS_H
#define WL_DRIVER_CALLS_H

/* Driver calls from P2. / P2 无线驱动的调用入口。 */
#if (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    #define CancelWlTimeout CancelWlTimeoutFromStop
    #define DisableWlIrqs Arm7DisableIrqMask
    #define EnableWlIrqs Arm7EnableIrqMask
    #define RadioReceiveMessage Arm7ReceiveMessage
    #define RadioSendMessage Arm7SendMessage
    #define ResetWlTxSlot ResetWlTxSlotVeneer
    #define SetWlPowerState SetWlPowerStateVeneer
#endif

#endif
