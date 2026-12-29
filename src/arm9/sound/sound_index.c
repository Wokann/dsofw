#include "nitro/mi.h"
#include "sound_archive.h"

struct SoundFileTable {
    u32 signature, size, count;
    struct SoundFileEntry files[];
};

struct SoundInfo {
    u32 signature, size;
    u32 sequences, archives, banks, waves, players;
};

struct InfoTable {
    u32 count;
    u32 offsets[];
};

static struct SoundArchive *CurrentArchive;

static inline void *ResolveOffset(void *base, u32 offset)
{
    return !offset ? 0 : (u8 *)base + offset;
}

void InitMemorySoundArchive(struct SoundArchive *archive, void *data)
{
    u32 i;

    MIi_CpuCopy32(data, &archive->header, sizeof(archive->header));
    archive->info = ResolveOffset(data, archive->header.infoOffset);
    archive->table = ResolveOffset(data, archive->header.tableOffset);
    archive->symbols = ResolveOffset(data, archive->header.symbolOffset);
    /* File entries cache addresses in the archive itself. INFO uses relative offsets.
     * 文件表原地缓存内存地址，INFO 表仍使用相对偏移。 */
    for (i = 0; i < archive->table->count; i++) {
        struct SoundFileEntry *entry = &archive->table->files[i];

        entry->address = ResolveOffset(data, entry->offset);
    }
    CurrentArchive = archive;
}

struct SoundArchive *GetSoundArchive(void)
{
    return CurrentArchive;
}

const struct SoundFileInfo *GetSequenceArchive(int index)
{
    struct SoundInfo *info = CurrentArchive->info;
    struct InfoTable *table = ResolveOffset(info, info->archives);

    if (!table)
        return 0;
    if (index < 0)
        return 0;
    if (index >= table->count)
        return 0;
    return ResolveOffset(CurrentArchive->info, table->offsets[index]);
}

const struct BankInfo *GetArchiveBank(int index)
{
    struct SoundInfo *info = CurrentArchive->info;
    struct InfoTable *table = ResolveOffset(info, info->banks);

    if (!table)
        return 0;
    if (index < 0)
        return 0;
    if (index >= table->count)
        return 0;
    return ResolveOffset(CurrentArchive->info, table->offsets[index]);
}

const struct SoundFileInfo *GetArchiveWave(int index)
{
    struct SoundInfo *info = CurrentArchive->info;
    struct InfoTable *table = ResolveOffset(info, info->waves);

    if (!table)
        return 0;
    if (index < 0)
        return 0;
    if (index >= table->count)
        return 0;
    return ResolveOffset(CurrentArchive->info, table->offsets[index]);
}

const struct PlayerInfo *GetArchivePlayer(int index)
{
    struct SoundInfo *info = CurrentArchive->info;
    struct InfoTable *table = ResolveOffset(info, info->players);

    if (!table)
        return 0;
    if (index < 0)
        return 0;
    if (index >= table->count)
        return 0;
    return ResolveOffset(CurrentArchive->info, table->offsets[index]);
}

void *GetSoundFile(u32 index)
{
    struct SoundFileTable *table = CurrentArchive->table;

    if (index >= table->count)
        return 0;
    return table->files[index].address;
}
