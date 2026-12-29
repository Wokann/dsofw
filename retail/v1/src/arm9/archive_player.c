#include "player_manager.h"

struct SequenceArchive {
    u8 header[24];
    u32 dataOffset, count;
    struct SequenceInfo sequences[];
};

struct WaveArchive;
void AssignWaveArchive(struct SoundBank *bank, int slot, struct WaveArchive *archive);

static const struct SequenceInfo *GetSequenceEntry(const struct SequenceArchive *archive, int index);

static const struct SequenceInfo *GetSequenceEntry(const struct SequenceArchive *archive, int index)
{
    const struct SequenceInfo *info;

    if (index < 0)
        return 0;
    if (index >= archive->count)
        return 0;
    info = &archive->sequences[index];
    if (info->offset == ~0UL)
        info = 0;
    return info;
}

int InitArchivePlayers(struct SoundHeap *heap)
{
    int player;

    GetSoundArchive();
    for (player = 0; player < 32; player++) {
        const struct PlayerInfo *info = GetArchivePlayer(player);

        if (info) {
            SetPlayerLimit(player, info->limit);
            if (info->heapSize && heap) {
                int i;

                for (i = 0; i < info->limit; i++) {
                    if (!CreatePlayerHeap(player, heap, info->heapSize))
                        return 0;
                }
            }
        }
    }
    return 1;
}

int StartArchiveSequence(struct SoundHandle *handle, int archive, int sound)
{
    const struct SoundFileInfo *file = GetSequenceArchive(archive);
    const struct SequenceArchive *data;
    const struct SequenceInfo *info;

    if (!file)
        return 0;
    data = GetSoundFile(file->file);
    if (!data)
        return 0;
    info = GetSequenceEntry(data, sound);
    return !info ? 0 : StartSequenceEntry(handle, info->player, info->bank, info->priority,
                                          info, data, archive, sound);
}

int StartPlayerSequence(struct SoundHandle *handle, int player, int bank, int priority,
                        int archive, int sound)
{
    const struct SoundFileInfo *file = GetSequenceArchive(archive);
    const struct SequenceArchive *data;
    const struct SequenceInfo *info;

    if (!file)
        return 0;
    data = GetSoundFile(file->file);
    if (!data)
        return 0;
    info = GetSequenceEntry(data, sound);
    if (!info)
        return 0;
    if (priority < 0)
        priority = info->priority;
    if (bank < 0)
        bank = info->bank;
    if (player < 0)
        player = info->player;
    return StartSequenceEntry(handle, player, bank, priority, info, data, archive, sound);
}

static int StartSequenceEntry(struct SoundHandle *handle, int player, int bankId, int priority,
                              const struct SequenceInfo *info, const struct SequenceArchive *archive,
                              int archiveId, int index)
{
    const struct BankInfo *bankInfo = GetArchiveBank(bankId);
    struct SoundPlayer *voice;
    struct SoundBank *bank;
    int i;

    if (!bankInfo)
        return 0;
    voice = AcquireSoundPlayer(handle, player, priority);
    if (!voice)
        return 0;
    bank = GetSoundFile(bankInfo->file);
    if (!bank) {
        ReleaseSoundPlayer(voice);
        return 0;
    }
    /* A missing slot is 0xffff. Every other wave archive must be resident.
     * 0xffff 表示空槽，其他槽位都必须能取得对应的波形库。 */
    for (i = 0; i < 4; i++) {
        if (bankInfo->waves[i] != 0xffff) {
            const struct SoundFileInfo *wave = GetArchiveWave(bankInfo->waves[i]);
            struct WaveArchive *data;

            if (!wave) {
                ReleaseSoundPlayer(voice);
                return 0;
            }
            data = GetSoundFile(wave->file);
            if (!data) {
                ReleaseSoundPlayer(voice);
                return 0;
            }
            AssignWaveArchive(bank, i, data);
        }
    }
    StartSoundPlayer(voice, (const u8 *)archive + archive->dataOffset, info->offset, bank);
    SetSequenceVolume(handle, info->volume);
    SetSequenceChannelPriority(handle, info->channelPriority);
    SetSequenceOrigin(handle, archiveId, index);
    return 1;
}
