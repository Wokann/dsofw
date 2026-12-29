#include "radio_service.h"

struct RadioCounterReply {
    u16 command, result, operation, error;
    u32 counters[45];
};

struct DriverReply *DriverCommand305(u16 *work);
struct DriverReply *DriverCommand307(u16 *work);
void CopyRadioCounters(const void *src, void *dst, u32 size);
static void ReportReadCountersError(u16 operation, u16 error);
static void ReportClearCountersError(u16 operation, u16 error);

void HandleRadioReadCounters(struct RadioPacket *packet)
{
    u32 work[128];
    struct DriverReply *response;
    struct RadioCounterReply *reply;

    GetWirelessService();
    response = DriverCommand307((u16 *)work);
    if (response->result) {
        ReportReadCountersError(0x307, response->result);
        return;
    }
    reply = BeginRadioReply();
    reply->command = 32;
    reply->result = RADIO_SUCCESS;
    /* The 92 halfwords include a result and a reserved halfword. / 92 个半字中，前两个是结果和保留半字。 */
    CopyRadioCounters(&response->data[1], reply->counters, sizeof(reply->counters));
    SendRadioReply(reply);
}

static void ReportReadCountersError(u16 operation, u16 error)
{
    struct RadioReply *reply = BeginRadioReply();
    reply->command = 32;
    reply->result = RADIO_FAILURE;
    reply->operation = operation;
    reply->error = error;
    SendRadioReply(reply);
}

void HandleRadioClearCounters(struct RadioPacket *packet)
{
    u32 work[128];
    struct DriverReply *response;
    struct RadioReply *reply;

    GetWirelessService();
    response = DriverCommand305((u16 *)work);
    if (response->result) {
        ReportClearCountersError(0x305, response->result);
        return;
    }
    reply = BeginRadioReply();
    reply->command = 31;
    reply->result = RADIO_SUCCESS;
    SendRadioReply(reply);
}

static void ReportClearCountersError(u16 operation, u16 error)
{
    struct RadioReply *reply = BeginRadioReply();
    reply->command = 31;
    reply->result = RADIO_FAILURE;
    reply->operation = operation;
    reply->error = error;
    SendRadioReply(reply);
}
