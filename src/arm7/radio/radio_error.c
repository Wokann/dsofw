#include "radio_service.h"

void ReportRadioError(int command, u16 operation, u16 error)
{
    struct RadioReply *reply = BeginRadioReply();

    reply->command = command;
    reply->result = RADIO_FAILURE;
    reply->operation = operation;
    reply->error = error;
    SendRadioReply(reply);
}
