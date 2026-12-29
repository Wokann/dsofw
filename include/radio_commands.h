#ifndef RADIO_COMMANDS_H
#define RADIO_COMMANDS_H

struct RadioPacket;
typedef void (*RadioHandler)(struct RadioPacket *packet);
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    enum { RADIO_COMMAND_COUNT = 39 };
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    enum { RADIO_COMMAND_COUNT = 40 };
#endif
extern const RadioHandler RadioCommands[RADIO_COMMAND_COUNT];

void HandleRadioIgnore(struct RadioPacket *packet);

#endif
