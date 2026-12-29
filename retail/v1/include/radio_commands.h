#ifndef RADIO_COMMANDS_H
#define RADIO_COMMANDS_H

struct RadioPacket;
typedef void (*RadioHandler)(struct RadioPacket *packet);
enum { RADIO_COMMAND_COUNT = 39 };
extern const RadioHandler RadioCommands[RADIO_COMMAND_COUNT];

void HandleRadioIgnore(struct RadioPacket *packet);

#endif
