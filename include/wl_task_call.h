#ifndef WL_TASK_CALL_H
#define WL_TASK_CALL_H

#if (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    #define ScheduleWlTask ScheduleWlTaskVeneer
#endif

#endif
