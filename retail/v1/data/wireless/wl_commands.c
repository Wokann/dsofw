#include "wl_command.h"

WlHandler WlCommand100;
WlHandler WlCommand101;
WlHandler WlCommand102;
WlHandler WlCommand103;
WlHandler WlCommand104;
WlHandler CommandReturnStatus3;
WlHandler WlSetGameInfo;
WlHandler WlPowerOff;
WlHandler WlEnterIdle;
WlHandler WlEnterReady;
WlHandler WlReset;
WlHandler WlClearCounters;
WlHandler WlReadVersion;
WlHandler WlReadCounters;
WlHandler WlReadState;
WlHandler WlRadioTest;
WlHandler WlResetManagement;
WlHandler WlConfigurePowerSave;
WlHandler WlBeginScan;
WlHandler WlBeginJoin;
WlHandler WlBeginAuthentication;
WlHandler WlBeginDisconnect;
WlHandler WlBeginAssociation;
WlHandler WlStartNetwork;
WlHandler WlBeginMeasure;
WlHandler WlReadAddress;
WlHandler WlReadChannels;
WlHandler WlReadConfiguredMode;
WlHandler WlReadPrivacyMode;
WlHandler WlSetParameters;
WlHandler WlSetMode;
WlHandler WlSetPeerLifetime;
WlHandler WlSetPeerLimit;
WlHandler WlSetBeaconReporting;

/* The dispatcher accepts the end index too, so keep the tables adjacent.
 * 分派器包含上界，表尾的下一条记录取决于相邻表的顺序。 */
const struct WlCommand WlCommands0100[] = {
    { 24,  2, WlCommand100 },
    {  4,  1, WlCommand101 },
    { 10,  1, WlCommand102 },
    { 12,  1, WlCommand103 },
    {  1,  1, WlCommand104 },
};

const struct WlCommand WlCommands0240[] = {
    {  0,  1, CommandReturnStatus3 },
    {  0,  1, CommandReturnStatus3 },
    {  0,  1, CommandReturnStatus3 },
    {  0,  1, CommandReturnStatus3 },
    {  0,  1, CommandReturnStatus3 },
    {  0,  1, WlSetGameInfo },
};

const struct WlCommand WlCommands0300[] = {
    {  0,  1, CommandReturnStatus3 },
    {  0,  1, WlPowerOff },
    {  0,  1, WlEnterIdle },
    {  0,  1, WlEnterReady },
    {  0,  1, WlReset },
    {  0,  1, WlClearCounters },
    {  0,  9, WlReadVersion },
    {  0, 92, WlReadCounters },
    {  0,  2, WlReadState },
    {  4,  1, WlRadioTest },
};

const struct WlCommand WlCommands0000[] = {
    {  1,  1, WlResetManagement },
    {  3,  1, WlConfigurePowerSave },
    { 31, 35, WlBeginScan },
    { 34,  5, WlBeginJoin },
    {  5,  6, WlBeginAuthentication },
    {  4,  4, WlBeginDisconnect },
    {  5,  3, WlBeginAssociation },
    {  0,  1, CommandReturnStatus3 },
    {  0,  1, CommandReturnStatus3 },
    { 23,  1, WlStartNetwork },
    { 12, 18, WlBeginMeasure },
};

const struct WlCommand WlCommands0280[] = {
    {  0,  1, CommandReturnStatus3 },
    {  0,  4, WlReadAddress },
    {  0,  1, CommandReturnStatus3 },
    {  0,  3, WlReadChannels },
    {  0,  2, WlReadConfiguredMode },
    {  0,  1, CommandReturnStatus3 },
    {  0,  2, WlReadPrivacyMode },
    {  0,  1, CommandReturnStatus3 },
    {  0,  1, CommandReturnStatus3 },
    {  0,  1, CommandReturnStatus3 },
    {  0,  1, CommandReturnStatus3 },
    {  0,  1, CommandReturnStatus3 },
    {  0,  1, CommandReturnStatus3 },
    {  0,  1, CommandReturnStatus3 },
    {  0,  1, CommandReturnStatus3 },
    {  0,  1, CommandReturnStatus3 },
    {  0,  1, CommandReturnStatus3 },
    {  0,  1, CommandReturnStatus3 },
    {  0,  1, CommandReturnStatus3 },
    {  0,  1, CommandReturnStatus3 },
    {  0,  1, CommandReturnStatus3 },
    {  0,  1, CommandReturnStatus3 },
};

const struct WlCommand WlCommands0200[] = {
    { 72,  1, WlSetParameters },
    {  0,  1, CommandReturnStatus3 },
    {  0,  1, CommandReturnStatus3 },
    {  0,  1, CommandReturnStatus3 },
    {  1,  1, WlSetMode },
    {  0,  1, CommandReturnStatus3 },
    {  0,  1, CommandReturnStatus3 },
    {  0,  1, CommandReturnStatus3 },
    {  0,  1, CommandReturnStatus3 },
    {  0,  1, CommandReturnStatus3 },
    {  0,  1, CommandReturnStatus3 },
    {  0,  1, CommandReturnStatus3 },
    {  0,  1, CommandReturnStatus3 },
    {  0,  1, CommandReturnStatus3 },
    {  0,  1, CommandReturnStatus3 },
    {  0,  1, CommandReturnStatus3 },
    {  0,  1, CommandReturnStatus3 },
    {  3,  1, WlSetPeerLifetime },
    {  1,  1, WlSetPeerLimit },
    {  0,  1, CommandReturnStatus3 },
    {  0,  1, CommandReturnStatus3 },
    {  1,  1, WlSetBeaconReporting },
};
