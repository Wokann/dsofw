#ifndef WL_SERVICE_CALLS_H
#define WL_SERVICE_CALLS_H

/* P4 uses local veneers for calls into P2. / P4 通过本地跳板调用 P2。 */
#if (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    #define AllocWlMessage AllocWlMessageVeneer
    #define ChangeWlState ChangeWlStateVeneer
    #define DisableWlIrqs DisableWlIrqsVeneer
    #define EnableWlIrqs EnableWlIrqsVeneer
    #define FreeWlMessage FreeWlMessageVeneer
    #define MoveWlMessage MoveWlMessageVeneer
    #define NextWlMessage NextWlMessageVeneer
    #define RadioSendMessage RadioSendMessageVeneer
    #define SendWlReply SendWlReplyVeneer
    #define StopWlActivity StopWlActivityVeneer
#endif

#endif
