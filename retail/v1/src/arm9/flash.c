#include "nitro/mi.h"
#include "arm9/cache.h"
#include "settings_flash.h"

#if FW_REGION == INTL && FW_INTL_VERSION < 3
    enum {
        DONE, SEND_READ, WAIT_READ, SEND_ENABLE, WAIT_ENABLE,
        SEND_PROGRAM, WAIT_PROGRAM, SEND_STATUS, WAIT_STATUS,
        CHECK_STATUS, SEND_DISABLE, WAIT_DISABLE
    };

    static volatile int flashState;
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    #include "timer.h"

    #if FW_REGION == INTL
        static volatile u16 flashResult;
    #elif FW_REGION == IQUE || FW_REGION == KOR
        static volatile u16 flashResult __attribute__((aligned(4)));
        u16 nextSequence __attribute__((aligned(4)));
    #endif
    extern volatile int flashReplyReady;

#endif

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

#if FW_REGION == INTL && FW_INTL_VERSION < 3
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
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
int TransferSettings(int operation, u32 offset, u32 size, void *buffer)
{
    enum { PROGRAM_PAGE = 3, CHECK_ENABLE, CHECK_PROGRAM, SEND_FF };
    enum { BUSY = 1, WRITE_ENABLED = 2, PROGRAM_ERROR = 0x20 };
    u64 start;
    int sent = 0;
    #if FW_REGION == IQUE || FW_REGION == KOR
        Arm9SetPxiReceiveCallback(FLASH_TAG, ReceiveFlashReply);
    #endif
    /* Send one request, then advance only after the ARM7 reply.
     * 发出请求后等待 ARM7 应答，再推进当前操作。 */
    for (;;) {
        if (!sent) {
            flashReplyReady = 0;
            switch (operation) {
            case FLASH_READ:
                sent = SendRead(offset, size, (u32)buffer);
                break;
            case FLASH_WRITE:
                sent = SendPxiWord(FLASH_TAG, FIRST(ENABLE) | LAST(0), 0) >= 0;
                break;
            case PROGRAM_PAGE:
                sent = SendProgram(offset, size, (u32)buffer);
                start = GetTick();
                break;
            case CHECK_ENABLE:
            case CHECK_PROGRAM:
                sent = SendStatus((u32)STATUS_BYTE);
                break;
            case SEND_FF:
                sent = SendPxiWord(FLASH_TAG, FIRST(0x2d) | LAST(0), 0) >= 0;
                break;
            }
        } else if (flashReplyReady == 1) {
            sent = 0;
            if (flashResult == 0) {
                switch (operation) {
                case FLASH_READ:
                    return 1;
                case FLASH_WRITE:
                    operation = CHECK_ENABLE;
                    break;
                case PROGRAM_PAGE:
                    operation = CHECK_PROGRAM;
                    break;
                case CHECK_ENABLE:
                case CHECK_PROGRAM:
                    InvalidateDataCacheRange(STATUS_BYTE, 1);
                    if (operation == CHECK_ENABLE) {
                        if (*STATUS_BYTE & WRITE_ENABLED)
                            operation = PROGRAM_PAGE;
                        else
                            return 0;
                    } else if (*STATUS_BYTE & BUSY) {
                        if ((*STATUS_BYTE & PROGRAM_ERROR) ||
                            (GetTick() - start) * 64 / 33514 > 4000)
                            operation = SEND_FF;
                        else
                            Arm9SwiWaitByLoop(0x4000);
                    } else {
                        return 1;
                    }
                    break;
                case SEND_FF:
                    return 0;
                }
            } else {
                return 0;
            }
        }
    }
}

void ReceiveFlashReply(u32 tag, u32 data, int error)
{
    flashResult = data & 0xff;
    flashReplyReady = 1;
    if (error)
        flashResult = 0xff;
    (void)flashResult;
}
#endif

#if FW_REGION == IQUE || FW_REGION == KOR
void ReadFirmwareRange(u32 offset, void *out, u32 size)
{
    InvalidateDataCacheRange(SettingsBuffer, size);
    while (!TransferSettings(FLASH_READ, offset, size, SettingsBuffer)) {}
    MI_CpuCopy8(SettingsBuffer, out, size);
}
#endif
