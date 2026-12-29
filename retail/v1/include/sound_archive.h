#ifndef SOUND_ARCHIVE_H
#define SOUND_ARCHIVE_H

#include "types.h"
#include "chat_sound.h"

extern struct UiSoundArchive NitroSoundArchive;

struct SoundHeap;
struct SoundFileTable;
struct SoundInfo;

struct SoundFileEntry {
    u32 offset, size;
    void *address;
    u32 reserved;
};

struct SequenceInfo {
    u32 offset;
    u16 bank;
    u8 volume, channelPriority, priority, player;
    u16 reserved;
};

struct ArchiveHeader {
    char signature[4];
    u16 byteOrder, version;
    u32 size;
    u16 headerSize, blockCount;
    u32 symbolOffset, symbolSize;
    u32 infoOffset, infoSize;
    u32 tableOffset, tableSize;
    u32 fileOffset, fileSize;
};

struct SoundArchive {
    struct ArchiveHeader header;
    u8 fileState[76];
    struct SoundFileTable *table;
    void *symbols;
    struct SoundInfo *volatile info;
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    u32 reserved[2];
#endif
};

struct PlayerInfo {
    u8 limit, reserved;
    u16 channels;
    u32 heapSize;
};

struct BankInfo {
    u32 file;
    u16 waves[4];
};

struct SoundFileInfo {
    u32 file;
};

void InitMemorySoundArchive(struct SoundArchive *archive, void *data);
struct SoundArchive *GetSoundArchive(void);
void *GetSoundFile(u32 index);
const struct PlayerInfo *GetArchivePlayer(int index);
const struct SoundFileInfo *GetArchiveWave(int index);
const struct BankInfo *GetArchiveBank(int index);
const struct SoundFileInfo *GetSequenceArchive(int index);
int InitArchivePlayers(struct SoundHeap *heap);
int StartArchiveSequence(struct SoundHandle *handle, int archive, int sound);
int StartPlayerSequence(struct SoundHandle *handle, int player, int bank, int priority, int archive, int sound);

#endif
