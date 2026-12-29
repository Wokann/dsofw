#include "slot2.h"

#define ROM_BASE ((const volatile u16 *)0x08000000)
#define ROM_LOGO ((const u16 *)0x08000004)
#define ROM_FIXED (*(const volatile u8 *)0x080000b4)
#define ROM_LOGO_TAIL ((const volatile u8 *)0x0800009e)
#define BIOS_LOGO ((const u16 *)0xffff0020)

u32 SelectProbeSequence(const volatile u8 *data, int length);

void Arm9SwiCpuSet(const void *src, void *dst, u32 control);

/* Four header groups, each with four sequences of six halfword offsets.
 * 卡带头选组，每组有四种序列，每种包含六个半字偏移。 */
static u16 Slot2ProbeOffsets[4][4][6] = {
    {
        { 0x479b, 0x7426, 0x11bc, 0x6d4f, 0x11bd, 0x32f1 },
        { 0x7fd9, 0x2ce7, 0x5da5, 0x11bd, 0x4610, 0x5da4 },
        { 0x4e90, 0x6173, 0x2a84, 0x4e91, 0x106a, 0x75fe },
        { 0x29c8, 0x7839, 0x420e, 0x5d1b, 0x7838, 0x12a8 },
    },
    {
        { 0x3f7d, 0x67b9, 0x26f3, 0x54ef, 0x7c23, 0x26f2 },
        { 0x6bc6, 0x4137, 0x15ab, 0x730d, 0x6bc7, 0x3b4f },
        { 0x5f24, 0x3dda, 0x253f, 0x1749, 0x3ddb, 0x70e6 },
        { 0x746c, 0x30f7, 0x531f, 0x6738, 0x531e, 0x1a51 },
    },
    {
        { 0x1971, 0x5b7d, 0x4ed6, 0x1970, 0x3f27, 0x75cb },
        { 0x3d62, 0x128c, 0x74b8, 0x2fad, 0x74b9, 0x64fd },
        { 0x6c9a, 0x4f3a, 0x276d, 0x73ef, 0x38b1, 0x4f3b },
        { 0x571e, 0x7ea3, 0x6249, 0x3587, 0x1b7c, 0x3586 },
    },
    {
        { 0x7afb, 0x67e4, 0x5c92, 0x67e5, 0x2bca, 0x438c },
        { 0x2e6f, 0x587f, 0x14b7, 0x2e6e, 0x4cb9, 0x6fa2 },
        { 0x38f0, 0x719e, 0x475a, 0x1f3c, 0x6ad8, 0x475b },
        { 0x5199, 0x3264, 0x7b41, 0x49ef, 0x5198, 0x1cd7 },
    },
};

static u16 Slot2LogoBuffer[110];

static void CopyLogoBlock(u16 *dst, int index);
static void ReadSlot2Logo(u16 *dst);
static int MatchesSlot2Logo(const u16 *logo);

int CheckSlot2Logo(void)
{
    int result;

    LockCartridge(0x6d);
    ReadSlot2Logo(Slot2LogoBuffer);
    result = MatchesSlot2Logo(Slot2LogoBuffer);
    ReleaseCartridge(0x6d);
    return result;
}

static int MatchesSlot2Logo(const u16 *logo)
{
    int i = 0;
    const u16 *expected = BIOS_LOGO;

    for (; i < 78; i++) {
        u16 mask = 0xffff;

        if (i == 76)
            mask ^= 0x84;
        else if (i == 77)
            mask ^= 3;
        u32 value = mask & logo[i];
        if (value != expected[i])
            return 0;
    }
    return 1;
}

static void ReadSlot2Logo(u16 *dst)
{
    const u16 *offsets;
    u32 sequence;
    int i;

    Arm9SwiCpuSet((ROM_FIXED & 0x80) ? (const void *)0x09fe1fe0 : (const void *)0x09ffffe0, dst, 10);
    const volatile u8 *tail = ROM_LOGO_TAIL;
    /* Header byte 0x9E selects the group. Bytes 0x9D through 0xB7 select the row.
     * 头部 0x9E 的低两位选组，0x9D 至 0xB7 的计算结果选组内序列。 */
    sequence = SelectProbeSequence(tail - 1, 27);
    offsets = Slot2ProbeOffsets[*tail & 3][sequence];
    /* The reads between blocks 3 and 8 are observable bus accesses.
     * 复制第 3 至 8 号块后各读一次总线，读取值不参与比较。 */
    for (i = 0; i < 11; i++) {
        CopyLogoBlock(dst, i);
        if (i >= 3 && i < 9)
            (void)ROM_BASE[*offsets++];
    }
}

static void CopyLogoBlock(u16 *dst, int index)
{
    Arm9SwiCpuSet((const u8 *)ROM_LOGO + index * 20, (u8 *)dst + index * 20, 10);
}

/* Read each cartridge byte once and mix it into all four bytes of the accumulator.
 * 每个卡带字节只读一次，依次异或到累加值的四个字节。 */
u32 SelectProbeSequence(const volatile u8 *data, int length)
{
    int remaining;
    u32 shift = 3, result = 0;
    u32 value, bits;

NextHeaderByte:
    value = *data;
    asm {
        ror result, shift
        mov remaining, #4
    }

MixByte:
    result ^= value;
    value <<= 8;
    asm {
        sub remaining, #1
        bgt MixByte
        add data, #1
        sub length, #1
        bgt NextHeaderByte
        add bits, result, #0
    }
    return (bits << 27) >> 30;
}
