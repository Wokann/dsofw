#include "nitro/mi.h"
#include "arm9/cache.h"
#include "settings_flash.h"

enum {
    DONE, SEND_READ, WAIT_READ, SEND_ENABLE, WAIT_ENABLE,
    SEND_PROGRAM, WAIT_PROGRAM, SEND_STATUS, WAIT_STATUS,
    CHECK_STATUS, SEND_DISABLE, WAIT_DISABLE
};

static volatile int flashState;

enum {
    FLASH_TAG = 4,
    ENABLE = 0x20, DISABLE, STATUS, READ, PROGRAM = 0x25
};

#define FIRST(cmd) (0x02000000 | ((cmd) << 8))
#define WORD(n) ((n) << 16)
#define LAST(n) (0x01000000 | WORD(n))

/* The second read buffer receives the status byte during writes.
 * 写入时借用第二份设置的缓冲区接收状态字节。 */
#define STATUS_BYTE ((u8 *)&SettingsBuffer[1])

int SendPxiWord(u32 tag, u32 data, int error);
void Arm9SwiWaitByLoop(u32 count);

static inline int SendRead(u32 offset, u32 size, u32 dst)
{
    if (SendPxiWord(FLASH_TAG, FIRST(READ) | ((offset >> 16) & 0xff), 0) < 0)
        return 0;
    if (SendPxiWord(FLASH_TAG, WORD(1) | (offset & 0xffff), 0) < 0)
        return 0;
    if (SendPxiWord(FLASH_TAG, WORD(2), 0) < 0)
        return 0;
    if (SendPxiWord(FLASH_TAG, WORD(3) | (size & 0xffff), 0) < 0)
        return 0;
    if (SendPxiWord(FLASH_TAG, WORD(4) | (dst >> 16), 0) < 0)
        return 0;
    if (SendPxiWord(FLASH_TAG, LAST(5) | (dst & 0xffff), 0) < 0)
        return 0;
    return 1;
}

static inline int SendProgram(u32 offset, u32 size, u32 src)
{
    if (SendPxiWord(FLASH_TAG, FIRST(PROGRAM) | ((offset >> 16) & 0xff), 0) < 0)
        return 0;
    if (SendPxiWord(FLASH_TAG, WORD(1) | (offset & 0xffff), 0) < 0)
        return 0;
    if (SendPxiWord(FLASH_TAG, WORD(2) | size, 0) < 0)
        return 0;
    if (SendPxiWord(FLASH_TAG, WORD(3) | (src >> 16), 0) < 0)
        return 0;
    if (SendPxiWord(FLASH_TAG, LAST(4) | (src & 0xffff), 0) < 0)
        return 0;
    return 1;
}

static inline int SendStatus(u32 dst)
{
    if (SendPxiWord(FLASH_TAG, FIRST(STATUS) | (dst >> 24), 0) < 0)
        return 0;
    if (SendPxiWord(FLASH_TAG, WORD(1) | ((dst >> 8) & 0xffff), 0) < 0)
        return 0;
    if (SendPxiWord(FLASH_TAG, LAST(2) | ((dst << 8) & 0xff00), 0) < 0)
        return 0;
    return 1;
}

void ReadFlash(u32 offset, u32 size, void *dst)
{
    flashState = SEND_READ;
    while (flashState != DONE) {
        if (flashState == SEND_READ) {
            if (SendRead(offset, size, (u32)dst) == 1)
                flashState = WAIT_READ;
            else
                Arm9SwiWaitByLoop(0x1000);
        }
    }
}

void WriteFlash(u32 offset, u32 size, const void *src)
{
    flashState = SEND_ENABLE;
    while (flashState != DONE) {
        switch (flashState) {
        case SEND_ENABLE:
            SendPxiWord(FLASH_TAG, FIRST(ENABLE) | LAST(0), 0);
            flashState = WAIT_ENABLE;
            break;
        case SEND_PROGRAM:
            SendProgram(offset, size, (u32)src);
            flashState = WAIT_PROGRAM;
            break;
        case SEND_STATUS:
            SendStatus((u32)STATUS_BYTE);
            flashState = WAIT_STATUS;
            break;
        case CHECK_STATUS:
            InvalidateDataCacheRange(STATUS_BYTE, 1);
            if (*STATUS_BYTE == 1) {
                Arm9SwiWaitByLoop(0x1000);
                flashState = SEND_STATUS;
            } else {
                flashState = SEND_DISABLE;
            }
            break;
        case SEND_DISABLE:
            SendPxiWord(FLASH_TAG, FIRST(DISABLE) | LAST(0), 0);
            flashState = WAIT_DISABLE;
            break;
        }
    }
}

void ReceiveFlashReply(u32 tag, u32 data, int error)
{
    u16 command = (data & 0x7f00) >> 8;
    u16 result = data & 0xff;
    if (error)
        result = 0xff;
    switch (command) {
    case READ:
        if (!result) flashState = DONE;
        else flashState = SEND_READ;
        break;
    case ENABLE:
        if (!result) flashState = SEND_PROGRAM;
        else flashState = SEND_ENABLE;
        break;
    case PROGRAM:
        if (!result) flashState = SEND_STATUS;
        else flashState = SEND_PROGRAM;
        break;
    case STATUS:
        if (!result) flashState = CHECK_STATUS;
        else flashState = SEND_STATUS;
        break;
    case DISABLE:
        if (!result) flashState = DONE;
        else flashState = SEND_DISABLE;
        break;
    }
}
