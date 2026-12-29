#include "wl_service_calls.h"
#include "wl_device.h"

void DrainWlQueue(struct WlQueue *queue);

void DrainWlQueue(struct WlQueue *queue)
{
    struct DriverMessage *message = queue->first;

    if (queue->count) {
        while (message != NO_MESSAGE) {
            struct DriverMessage *next = NextWlMessage(message);
            FreeWlMessage(queue, message);
            message = next;
        }
    }
}
