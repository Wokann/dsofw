#include "radio_service.h"

void ClearRadioOptions(u16 value, void *dst, u32 bytes);
void ClearRadioSettings(u16 value, void *dst, u32 bytes);
void FillRadioSettings(u16 value, void *dst, u32 bytes);

int PrepareRadioDriver(int command, u16 *work)
{
    struct WirelessState *state = GetWirelessService()->state;
    struct DriverSettings *settings = (struct DriverSettings *)work;
    struct DriverReply *reply;
    volatile u16 zero, clear, disabled;

    SwapRadioAddress(settings->address, state->status->localAddress);
    settings->retryLimit = 7;
    settings->enabledChannels = state->status->driverChannels;
    settings->rateMode = state->status->rateMode;
    settings->mode = state->status->role;
    if (!state->status->useOptions) {
        settings->privacyMode = 0;
        settings->keyIndex = 0;
        zero = 0;
        ClearRadioOptions(zero, settings->keys, sizeof(settings->keys));
        settings->authenticationMode = 0;
    } else {
        u32 dma = GetWirelessService()->dma;
        settings->privacyMode = state->status->optionIndex;
        settings->keyIndex = 0;
        CopyRadioPayload(dma, state->status->options, settings->keys, sizeof(settings->keys));
        settings->authenticationMode = 1;
    }
    settings->omitBeaconSsid = 1;
    settings->requireProbeSsid = 1;
    if (state->status->role == 1)
        settings->beaconLossLimit = 0;
    else
        settings->beaconLossLimit = 16;
    settings->postBeacon = 10;
    clear = 0;
    ClearRadioSettings(clear, settings->ssidMask, 4 * sizeof(u16));
    disabled = 0xffff;
    FillRadioSettings(disabled, settings->ssidMask + 4, 12 * sizeof(u16));
    settings->shortPreamble = state->status->shortPreamble;
    reply = ConfigureRadioDriver(work);
    if (reply->result) {
        ReportRadioError(command, 0x200, reply->result);
        return 0;
    }
    return 1;
}
