#include "radio_service.h"

#define RADIO_VCOUNT (*(volatile u16 *)0x04000006)

#if FW_REGION == INTL && FW_INTL_VERSION < 3
    int DivideNextFrameTime(int time, int divisor);
    int DivideCurrentFrameTime(int time, int divisor);
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    int DivideFrameTime(int time, int divisor);
#endif

u16 RadioFrameDeadline(u16 length, u16 receiveSize, u16 receivers)
{
    u16 count = 0;
    int i;
    u32 required;
    u16 line;
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    u16 time;
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    int time;
#endif

    for (i = 0; i < 16; i++) {
        if (receivers & (1 << i))
            count++;
    }
    /* Budget for the outgoing frame and one reply per receiver.
     * 估算发出一帧并接收各站点回复所需的时间。 */
    required = ((length + 34) << 2) + 96 + (receiveSize * count + 904);
    line = RADIO_VCOUNT;

#if FW_REGION == INTL && FW_INTL_VERSION < 3
    /* After line 260, count through the next 263-line frame. / 超过第 260 行时按下一帧计算。 */
    if (line > 260)
        time = DivideNextFrameTime((521 - line) * 127, 20);
    else
        time = DivideCurrentFrameTime((258 - line) * 127, 20);
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    time = 258 - line;
    if (time < 0)
        time += 263;
    time = DivideFrameTime(time * 127, 20);
#endif

    if (time * 10 < required)
        time = 0;
    return time;
}
