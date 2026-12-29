#include "wl_device.h"

struct DriverMessage *NextWlMessage(struct DriverMessage *message)
{
    return message->header.link.next;
}
