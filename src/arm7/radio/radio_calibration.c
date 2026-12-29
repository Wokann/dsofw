#include "radio_boot.h"
#include "spi.h"

void FillRadioParams(u16 value, void *dst, u32 size);
static u32 WaitBootBaseband(void);
static u32 WaitBootRf(void);
static void WaitRadioFlash(void);

void LoadRadioParams(struct RadioParams *params)
{
    volatile u16 zero = 0;

    FillRadioParams(zero, params, sizeof(*params));
    ReadRadioFlash(RF_PARAMS_OFFSET, 1, &params->type);
    ReadRadioFlash(RF_PARAMS_OFFSET + 1, 1, &params->width);
    ReadRadioFlash(RF_PARAMS_OFFSET + 2, 1, &params->count);
    ReadRadioFlash(RF_PARAMS_OFFSET + 3, 1, &params->rfChannelRows);
}

static void InitBootBaseband(void)
{
    u32 i, offset, value;

    BB_MODE = 0x100;
    offset = BASEBAND_OFFSET;
    value = 0;
    i = 0;
    do {
        ReadRadioFlash(offset, 1, &value);
        WriteBootBaseband(i, value);
        offset++;
    } while (++i < BASEBAND_COUNT);
}

static void ConfigureBootRf(struct RadioParams *params)
{
    /* Bit 7 selects the mode in bit 8 of RF_CONTROL. / 宽度字节的位 7 移至控制寄存器的位 8。 */
    u32 mode = ((u32)params->width >> 7) << 8;

#if FW_REGION == INTL && FW_INTL_VERSION < 3
    params->width &= 0x7f;
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    params->width = params->width & 0x7f;
#endif
    mode |= params->width;
    RF_CONTROL = mode;
}

u16 ReadBootBaseband(u32 reg)
{
    WaitBootBaseband();
    BB_CONTROL = 0x6000 | reg;
    WaitBootBaseband();
    return BB_READ;
}

int WriteBootBaseband(u32 reg, u32 value)
{
    WaitBootBaseband();
    BB_WRITE = value;
    BB_CONTROL = 0x5000 | reg;
    WaitBootBaseband();
    return 0;
}

static u32 WaitBootBaseband(void)
{
    u32 left = RADIO_TIMEOUT;

    while (left) {
        if (!(BB_BUSY & 1))
            break;
        left--;
    }
    return left;
}

void WriteBootRf(u32 value)
{
    WaitBootRf();
    RF_LOW = value;
    RF_HIGH = value >> 16;
    WaitBootRf();
}

static u32 WaitBootRf(void)
{
    u32 left = RADIO_TIMEOUT;

    while (left) {
        if (!(RF_BUSY & 1))
            break;
        left--;
    }
    return left;
}

void ReadRadioFlash(u32 offset, u32 size, void *dst)
{
    WaitRadioFlash();
    Arm7ReadFlash(offset, size, dst);
}

static void WaitRadioFlash(void)
{
    WaitFlashWriteDisable(ReadFlashStatus);
}

int InitRadioPower(void)
{
    struct RadioParams params;

    if (!CheckRadioConfig())
        return 0;
    POWER_CONTROL |= 2;
    WIFI_WAIT = 0x30;
    LoadRadioParams(&params);
    PowerUpRadio();
    InitBootBaseband();
    ConfigureBootRf(&params);
    PowerDownRadio(params.type);
    POWER_CONTROL &= ~2;
    return 1;
}
