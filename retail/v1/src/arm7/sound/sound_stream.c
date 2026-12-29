#include "sound_driver.h"

struct SequenceCache {
    const unsigned char *begin, *end;
    union {
        u32 words[4];
        unsigned char bytes[16];
    } data;
};

static struct SequenceCache SequenceCache;

void CacheSequenceData(const unsigned char *address)
{
    /* Refill four words starting at the containing word. / 从所在字的首地址起缓存四个字。 */
    const u32 *source = (const u32 *)((u32)address & ~3);

    SequenceCache.begin = (const unsigned char *)source;
    SequenceCache.end = (const unsigned char *)source + 16;
    SequenceCache.data.words[0] = source[0];
    SequenceCache.data.words[1] = source[1];
    SequenceCache.data.words[2] = source[2];
    SequenceCache.data.words[3] = source[3];
}

static unsigned char FetchSequenceByte(const unsigned char *address)
{
    if ((u32)address < (u32)SequenceCache.begin || (u32)address >= (u32)SequenceCache.end)
        CacheSequenceData(address);
    return SequenceCache.data.bytes[(u32)address - (u32)SequenceCache.begin];
}

unsigned char ReadSequenceByte(struct SoundTrack *track)
{
    unsigned char value = FetchSequenceByte(track->cursor);
    track->cursor++;
    return value;
}

u16 ReadSequenceHalfword(struct SoundTrack *track)
{
    u16 value = FetchSequenceByte(track->cursor);
    track->cursor++;
    value |= FetchSequenceByte(track->cursor) << 8;
    track->cursor++;
    return value;
}

u32 ReadSequenceOffset(struct SoundTrack *track)
{
    u32 value = FetchSequenceByte(track->cursor);
    track->cursor++;
    value |= FetchSequenceByte(track->cursor) << 8;
    track->cursor++;
    value |= FetchSequenceByte(track->cursor) << 16;
    track->cursor++;
    return value;
}

u32 ReadSequenceLength(struct SoundTrack *track)
{
    u32 length = 0;
    unsigned char byte;

    do {
        byte = FetchSequenceByte(track->cursor);
        track->cursor++;
        length = (length << 7) | (byte & 0x7f);
    } while (byte & 0x80);
    return length;
}

int ReadSequenceArgument(struct SoundTrack *track, struct SoundPlayer *player, int type)
{
    /* V1 leaves r5 unchanged for an unknown type or missing variable.
     * 类型无效或找不到变量时，V1 沿用传入的 r5。 */
    int result;

    switch (type) {
    case 0:
        result = ReadSequenceByte(track);
        break;
    case 1:
        result = ReadSequenceHalfword(track);
        break;
    case 2:
        result = ReadSequenceLength(track);
        break;
    case 4: {
        short *value = GetSequenceVariable(player, ReadSequenceByte(track));
        if (value)
            result = *value;
        break;
    }
    case 3: {
        int lo = (short)ReadSequenceHalfword(track);
        int hi = (short)ReadSequenceHalfword(track);
        u32 random = NextSoundRandom();

        result = (hi - lo + 1) * random;
        result = (result >> 16) + lo;
        break;
    }
    }
    return result;
}
