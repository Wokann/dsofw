#include "nitro/mi.h"
#include "types.h"

struct LogoInput {
    u32 (*open)(const void *src, void *dst, const void *work);
    int (*close)(const void *src);
    u8 (*readByte)(const void *src);
    u16 (*readHalf)(const void *src);
    u32 (*readWord)(const void *src);
};

struct LogoEncoding {
    u16 sourceBytes;
    u8 sourceBits;
    u8 outputBits;
    u32 colorOffset : 31;
    u32 includeZero : 1;
};

struct LogoTree {
    u32 header;
    u8 nodes[32];
};

static u32 OpenLogo(const void *src, void *dst, const void *work);
static int CloseLogo(const void *src);
static u8 ReadLogoByte(const void *src);
static u32 ReadLogoWord(const void *src);

/* BIOS Huffman callbacks, followed by the fixed tree for the 156-byte stream.
 * BIOS 霍夫曼读取回调及卡带头 156 字节压缩流对应的固定树。 */
const struct LogoInput LogoInput = { OpenLogo, CloseLogo, ReadLogoByte, 0, ReadLogoWord };
const struct LogoTree LogoTree = {
    (0xd4 << 8) | 0x24,
    {
        0x0f, 0x40, 0x00, 0x00, 0x00, 0x01, 0x81, 0x82,
        0x82, 0x83, 0x0f, 0x83, 0x0c, 0xc3, 0x03, 0x83,
        0x01, 0x83, 0x04, 0xc3, 0x08, 0x0e, 0x02, 0xc2,
        0x0d, 0xc2, 0x07, 0x0b, 0x06, 0x0a, 0x05, 0x09
    }
};

/* Expand into the whole 0x700-byte scratch buffer. Only 26 tiles are copied.
 * 展开缓冲区为 0x700 字节，最终只复制前 26 个图块。 */
struct LogoEncoding LogoEncoding = { 0x1c0, 1, 4, 0, 0 };

void Arm9SwiHuffUnComp(const void *src, void *dst, void *work, const struct LogoInput *input);
void SwiDiff16UnFilter(const void *src, void *dst);
void Arm9SwiBitUnPack(const void *src, void *dst, const struct LogoEncoding *encoding);
void UnpackLogo(const void *src, void *scratch, void *work);

void DecodeCardLogo(const void *src, void *dst, int color, void *scratch)
{
    u32 work[64];

    LogoEncoding.colorOffset = color - 1;
    UnpackLogo(src, scratch, work);
    MIi_CpuCopyFast(scratch, dst, 0x340);
}

static u32 OpenLogo(const void *src, void *dst, const void *work)
{
    if (work)
        return ReadLogoWord(src);
    return 0;
}

static int CloseLogo(const void *src)
{
    return 0;
}

static u8 ReadLogoByte(const void *src)
{
    return *(const u8 *)src;
}

static u32 ReadLogoWord(const void *src)
{
    return *(const u32 *)src;
}

asm void UnpackLogo(const void *src, void *scratch, void *work)
{
    push {r0, r1, r2, r4, lr}

    ldr r0, =LogoTree
    add r1, r2, #0
    add r4, r1, #0
    mov r2, #36
    /* MWLD selects BLX for the ARM routine. / 由链接器选择跨指令集的 BLX。 */
    bl MIi_CpuCopy16
    ldr r0, [sp, #0]
    mov r2, #36
    add r1, r4, r2
    mov r2, #156
    bl MIi_CpuCopy16

    add r0, r4, #0
    ldr r1, [sp, #4]
    mov r2, #1
    lsl r2, r2, #8
    add r2, r2, r1
    ldr r3, =LogoInput
    bl Arm9SwiHuffUnComp

    ldr r0, [sp, #4]
    ldr r2, =0xd082
    str r2, [r0]
    add r1, r4, #0
    bl SwiDiff16UnFilter

    add r0, r4, #0
    ldr r1, [sp, #4]
    ldr r2, =LogoEncoding
    bl Arm9SwiBitUnPack
    pop {r0, r1, r2, r4, pc}
}

asm void SwiDiff16UnFilter(const void *src, void *dst)
{
    swi 0x18
    bx lr
}
