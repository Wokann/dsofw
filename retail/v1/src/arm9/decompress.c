#include "types.h"

#pragma thumb off

#include "boot_shared.h"

enum {
    LENGTH_STREAM,
    DISTANCE_STREAM,
    STREAM_COUNT
};

enum {
    LENGTH_BITS = 9,
    DISTANCE_BITS = 11,
    LENGTH_NODES = 1 << LENGTH_BITS,
    DISTANCE_NODES = 1 << DISTANCE_BITS,
    ZERO_BRANCH = 0x4000,
    ONE_BRANCH = 0x8000,
    NODE_MASK = 0x3fff
};

static u32 P345ShiftedWords[STREAM_COUNT];
static int P345BitPositions[STREAM_COUNT];
static int P345StreamOffsets[STREAM_COUNT];
static int P345NodeBaseIds[STREAM_COUNT];
static u16 P345TreeStack[256];
static int P345LengthZeroChildren[2 * LENGTH_NODES];
static int P345LengthOneChildren[2 * LENGTH_NODES];
static int P345DistanceOneChildren[2 * DISTANCE_NODES];
static int P345DistanceZeroChildren[2 * DISTANCE_NODES];

static inline u32 ReadWord(const u8 *data, int offset)
{
    return ((u32)data[offset] << 24) | ((u32)data[offset + 1] << 16) |
           ((u32)data[offset + 2] << 8) | data[offset + 3];
}

u32 ReadP345Bits(const u8 *data, int count, int stream)
{
    int offset = P345StreamOffsets[stream];
    int position = P345BitPositions[stream];
    u32 word = P345ShiftedWords[stream];
    u32 result;

    if (position + count > 32) {
        u32 next = ReadWord(data, offset);
        result = word >> (32 - count);
        result |= next >> (64 - count - position);
        P345ShiftedWords[stream] = next << (position + (count - 32));
        P345StreamOffsets[stream] = offset + 4;
        P345BitPositions[stream] = position + (count - 32);
        return result;
    } else if (position + count == 32) {
        result = word >> (32 - count);
        P345ShiftedWords[stream] = ReadWord(data, offset);
        P345StreamOffsets[stream] = offset + 4;
        P345BitPositions[stream] = 0;
        return result;
    } else {
        result = word >> (32 - count);
        P345ShiftedWords[stream] = word << count;
        P345BitPositions[stream] = position + count;
        return result;
    }
}

static inline int BuildTree(const u8 *data, int stream, int width, int *one, int *zero)
{
    int node;
    int next = P345NodeBaseIds[stream];
    int top = 0;

    node = next;

    /* Push one first so the zero subtree is decoded first. / 先压入 1 分支，先解码 0 子树。 */
    for (;;) {
        if (ReadP345Bits(data, 1, stream)) {
            P345TreeStack[top] = node | ONE_BRANCH;
            P345TreeStack[top + 1] = node | ZERO_BRANCH;
            node++;
            next++;
            top += 2;
            continue;
        }

        int value = ReadP345Bits(data, width, stream);
        for (;;) {
            int entry = P345TreeStack[--top];

            if (entry & ONE_BRANCH) {
                one[entry & NODE_MASK] = value;
                value = entry & NODE_MASK;
                if (!top)
                    return value;
            } else {
                zero[entry & NODE_MASK] = value;
                node = next;
                break;
            }
        }
    }
}

int BuildP345LengthTree(const u8 *data)
{
    return BuildTree(data, LENGTH_STREAM, LENGTH_BITS,
                      P345LengthOneChildren, P345LengthZeroChildren);
}

int BuildP345DistanceTree(const u8 *data)
{
    return BuildTree(data, DISTANCE_STREAM, DISTANCE_BITS,
                      P345DistanceOneChildren, P345DistanceZeroChildren);
}

u32 DecompressP345(void *dst, const void *src)
{
    u8 *out = dst;
    const u8 *data = src;
    int size = ((u32)data[5] << 16) | ((u32)data[6] << 8) | data[7];
    int distanceOffset = ReadWord(data, 8);
    int lengthRoot, distanceRoot;
    int distance;
    int value;
    int written;

    if (out + size > (u8 *)MAIN_LIMIT)
        return 0;
    P345StreamOffsets[LENGTH_STREAM] = 12;
    P345StreamOffsets[DISTANCE_STREAM] = distanceOffset;
    P345BitPositions[LENGTH_STREAM] = P345BitPositions[DISTANCE_STREAM] = 0;
    P345NodeBaseIds[LENGTH_STREAM] = LENGTH_NODES;
    P345NodeBaseIds[DISTANCE_STREAM] = DISTANCE_NODES;

    /* Prime both big-endian streams. / 分别预读两个大端位流的首字。 */
    ReadP345Bits(data, 32, LENGTH_STREAM);
    ReadP345Bits(data, 32, DISTANCE_STREAM);
    lengthRoot = BuildP345LengthTree(data);
    distanceRoot = BuildP345DistanceTree(data);

    written = 0;
    while (written < size) {
        value = lengthRoot;

        while (value >= LENGTH_NODES) {
            if (ReadP345Bits(data, 1, LENGTH_STREAM))
                value = P345LengthOneChildren[value];
            else
                value = P345LengthZeroChildren[value];
        }
        if (value < 256) {
            out[written++] = value;
        } else {
            int start;

            distance = distanceRoot;

            while (distance >= DISTANCE_NODES) {
                if (ReadP345Bits(data, 1, DISTANCE_STREAM))
                    distance = P345DistanceOneChildren[distance];
                else
                    distance = P345DistanceZeroChildren[distance];
            }
            start = written - distance - 1;
            /* Codes 256..511 copy 3..258 bytes, allowing overlap. / 允许重叠复制。 */
            value -= 253;
            while (value > 0) {
                out[written] = out[start];
                written++;
                value--;
                start++;
            }
        }
    }
    return written;
}
