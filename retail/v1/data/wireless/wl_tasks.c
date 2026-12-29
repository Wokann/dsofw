#include "wl_command.h"

void RunWlScan(void);
void RunWlJoin(void);
void RunWlAuthentication(void);
void RunWlAssociation(void);
void WlEmptyTask(void);
void RunWlMeasure(void);
void ReceiveWlData(void);
void ReceiveWlManagement(void);
void FinishWlBeacon(void);
void ReceiveWlFragment(void);
void AgeWlPeers(void);
void DispatchWlCommand(void);
void ReceiveWlRequest(void);
void RunWlBeaconLoss(void);
void FinishWlTxSlots(void);
void DrainWlRxRing(void);
void FinishWlTxSlot3(void);
void AgeWlFragments(void);
void AgeWlBeacons(void);
void FlushWlReplies(void);
void ResumeWlTx(void);
void ReportWlErrors(void);

WlTask *const WlTasks[] = {
    RunWlScan,
    RunWlJoin,
    RunWlAuthentication,
    RunWlAssociation,
    WlEmptyTask,
    RunWlMeasure,
    ReceiveWlData,
    ReceiveWlManagement,
    FinishWlBeacon,
    ReceiveWlFragment,
    AgeWlPeers,
    DispatchWlCommand,
    ReceiveWlRequest,
    RunWlBeaconLoss,
    FinishWlTxSlots,
    DrainWlRxRing,
    FinishWlTxSlot3,
    AgeWlFragments,
    AgeWlBeacons,
    FlushWlReplies,
    ResumeWlTx,
    ReportWlErrors,
};
