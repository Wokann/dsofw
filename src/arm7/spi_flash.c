#include "spi.h"

enum { FLASH_SELECT = SPI_ENABLE | SPI_FLASH, FLASH_HOLD = FLASH_SELECT | SPI_HOLD };
enum {
    FLASH_READ = 3, FLASH_DISABLE = 4, FLASH_STATUS = 5, FLASH_ENABLE = 6,
    FLASH_WRITE = 0x0a, FLASH_ERASE = 0xdb
};

u16 FlashWords[16] __attribute__((aligned(4)));

void EnableFlashWrite(void)
{
    WaitSpi();
    SPI_CONTROL = FLASH_SELECT;
    SPI_DATA = FLASH_ENABLE;
    WaitSpi();
}

void DisableFlashWrite(void)
{
    WaitSpi();
    SPI_CONTROL = FLASH_SELECT;
    SPI_DATA = FLASH_DISABLE;
    WaitSpi();
}

void ReadFlashStatus(u8 *status)
{
    WaitSpi();
    SPI_CONTROL = FLASH_HOLD;
    SPI_DATA = FLASH_STATUS;
    WaitSpi();
    SPI_CONTROL = FLASH_SELECT;
    SPI_DATA = 0;
    WaitSpi();
    *status = ReadSpiByte();
}

void Arm7ReadFlash(u32 offset, u32 size, u8 *dest)
{
    u16 address[3];
    int i;

    if (size < 1)
        return;
    address[0] = (offset & 0xff0000) >> 16;
    address[1] = (offset & 0xff00) >> 8;
    address[2] = offset & 0xff;
    WaitSpi();
    SPI_CONTROL = FLASH_HOLD;
    SPI_DATA = FLASH_READ;
    for (i = 0; i < 3; i++) {
        WaitSpi();
        SPI_DATA = address[i] & 0xff;
    }
    WaitSpi();
    for (i = 0; i < size - 1; i++) {
        SPI_DATA = 0;
        WaitSpi();
        dest[i] = ReadSpiByte();
    }
    SPI_CONTROL = FLASH_SELECT;
    SPI_DATA = 0;
    WaitSpi();
    dest[i] = ReadSpiByte();
}

void WriteFlashPage(u32 offset, u16 size, const u8 *src)
{
    u16 address[3];
    int i;

    if (size < 1)
        return;
    /* A page write stops at the next 256-byte boundary. / 写入不能跨越 256 字节页界。 */
    if (((offset + size - 1) >> 8) > (offset >> 8))
        size = 256 - (offset & 0xff);
    address[0] = (offset & 0xff0000) >> 16;
    address[1] = (offset & 0xff00) >> 8;
    address[2] = offset & 0xff;
    WaitSpi();
    SPI_CONTROL = FLASH_HOLD;
    SPI_DATA = FLASH_WRITE;
    for (i = 0; i < 3; i++) {
        WaitSpi();
        SPI_DATA = address[i] & 0xff;
    }
    for (i = 0; i < size - 1; i++) {
        WaitSpi();
        SPI_DATA = src[i] & 0xff;
    }
    WaitSpi();
    SPI_CONTROL = FLASH_SELECT;
    SPI_DATA = src[i] & 0xff;
    WaitSpi();
}

void EraseFlashPage(u32 offset)
{
    u16 high = (offset & 0xff0000) >> 16;
    u16 mid = (offset & 0xff00) >> 8;
    u16 low = offset & 0xff;

    WaitSpi();
    SPI_CONTROL = FLASH_HOLD;
    SPI_DATA = FLASH_ERASE;
    WaitSpi();
    SPI_DATA = high & 0xff;
    WaitSpi();
    SPI_DATA = mid & 0xff;
    WaitSpi();
    SPI_CONTROL = FLASH_SELECT;
    SPI_DATA = low & 0xff;
    WaitSpi();
}

#if (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
void EraseFlashChip(void)
{
    WaitSpi();
    SPI_CONTROL = FLASH_SELECT;
    SPI_DATA = 0xc7;
    WaitSpi();
}

void ReadFlashId(u8 *id)
{
    WaitSpi();
    SPI_CONTROL = FLASH_HOLD;
    SPI_DATA = 0x9f;
    WaitSpi();
    SPI_DATA = 0;
    WaitSpi();
    id[0] = ReadSpiByte();
    SPI_CONTROL = FLASH_SELECT;
    SPI_DATA = 0;
    WaitSpi();
    id[1] = ReadSpiByte();
}

void SendFlashFF(void)
{
    WaitSpi();
    SPI_CONTROL = FLASH_SELECT;
    SPI_DATA = 0xff;
    WaitSpi();
}
#endif

void InitFlashService(void)
{
    int i;

    for (i = 0; i < 16; i++)
        FlashWords[i] = 0;
}
