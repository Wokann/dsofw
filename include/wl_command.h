#ifndef WL_COMMAND_H
#define WL_COMMAND_H

#include "radio_service.h"

typedef void WlTask(void);
extern WlTask *const WlTasks[];

typedef int WlHandler(struct DriverMessage *request, struct DriverReply *reply);

struct WlCommand {
    u16 requestWords, replyWords;
    WlHandler *handler;
};

extern const struct WlCommand WlCommands0000[], WlCommands0100[], WlCommands0200[];
extern const struct WlCommand WlCommands0240[], WlCommands0280[], WlCommands0300[];

#endif
