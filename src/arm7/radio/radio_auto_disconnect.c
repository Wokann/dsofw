#include "radio_service.h"

void HandleRadioAutoDisconnect(struct RadioPacket *packet)
{
    DisconnectRadioPeers(packet, 1);
}
