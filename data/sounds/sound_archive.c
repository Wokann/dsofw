#include "layout.h"
#include "sound_archive.h"
#include "ui_sound.h"
#include "sound_instrument.h"
#include "sequence_commands.h"
#include "layout_checks.h"

CHECK_SIZE(ArchiveHeader, 0x30);
CHECK_SIZE(SoundFileEntry, 0x10);
CHECK_SIZE(SequenceInfo, 0x0c);

struct BlockHeader {
    char signature[4];
    u32 size;
};

struct UiSoundInfo {
    struct BlockHeader header;
    u32 sequences, archives, banks, waves, players, groups, streamPlayers, streams;
    u32 reserved[6];
    u32 sequenceCount;
    u32 archiveCount, archiveEntry;
    struct SoundFileInfo archive;
    u32 bankCount, bankEntry;
    struct BankInfo bank;
    u32 waveCount, waveEntry;
    struct SoundFileInfo wave;
    u32 playerCount, groupCount, streamPlayerCount, streamCount;
};

struct UiSoundFat {
    struct BlockHeader header;
    u32 count;
    struct SoundFileEntry files[3];
};

/* Measure blocks before resolving jumps, including jumps between sequences.
 * 先计算各段长度，再解析段内和跨序列的跳转。 */
struct SequenceBytes {
#define TARGET(label) 0
#define BLOCK(name, body) u8 name[sizeof((u8[]) { body })];
#include "sequences.inc"
#undef BLOCK
#undef TARGET
};

struct BankPrograms {
#define EMPTY()
#define INSTRUMENT(name, type, wave, archive, key, a, d, s, r, pan) struct InstrumentParams name;
#include "bank.inc"
#undef INSTRUMENT
#undef EMPTY
};

struct UiBank {
    char signature[4];
    u16 byteOrder, version;
    u32 size;
    u16 headerSize, blockCount;
    struct BlockHeader data;
    u32 reserved[8];
    u32 count, instruments[30];
    struct BankPrograms programs;
};

struct UiSequences {
    char signature[4];
    u16 byteOrder, version;
    u32 size;
    u16 headerSize, blockCount;
    struct BlockHeader data;
    u32 dataOffset, count;
    struct SequenceInfo entries[SFX_COUNT];
    struct SequenceBytes bytes;
};

struct UiSoundArchive {
    struct ArchiveHeader header;
    u32 reserved[4];
    struct UiSoundInfo info;
    struct UiSoundFat fat;
    struct BlockHeader file;
    u32 fileCount, padding[6];
    struct UiSequences sequences;
    u8 afterSequences[16];
    struct UiBank bank;
    u8 afterBank[8];
    u8 waves[sizeof((u8[]) {
#include "waves.swar.inc"
    })];
    u8 afterWaves[4];
};

#define ARCHIVE_OFFSET(field) OFFSET(UiSoundArchive, field)
#define INFO_OFFSET(field) OFFSET(UiSoundInfo, field)
#define FILE_ENTRY(field) { ARCHIVE_OFFSET(field), sizeof(NitroSoundArchive.field), 0, 0 }

/* The loader caches file addresses in the FAT at runtime. / 载入时会向 FAT 回写文件地址。 */
struct UiSoundArchive NitroSoundArchive = {
    {
        "SDAT", 0xfeff, 0x0100, sizeof(struct UiSoundArchive), ARCHIVE_OFFSET(info), 3,
        0, 0,
        ARCHIVE_OFFSET(info), sizeof(struct UiSoundInfo),
        ARCHIVE_OFFSET(fat), sizeof(struct UiSoundFat),
        ARCHIVE_OFFSET(file), sizeof(struct UiSoundArchive) - ARCHIVE_OFFSET(file)
    },
    { 0 },
    {
        { "INFO", sizeof(struct UiSoundInfo) },
        INFO_OFFSET(sequenceCount), INFO_OFFSET(archiveCount), INFO_OFFSET(bankCount),
        INFO_OFFSET(waveCount), INFO_OFFSET(playerCount), INFO_OFFSET(groupCount),
        INFO_OFFSET(streamPlayerCount), INFO_OFFSET(streamCount),
        { 0 },
        0,
        1, INFO_OFFSET(archive), { 0 },
        1, INFO_OFFSET(bank), { 1, { 0, 0xffff, 0xffff, 0xffff } },
        1, INFO_OFFSET(wave), { 2 },
        0, 0, 0, 0
    },
    {
        { "FAT ", sizeof(struct UiSoundFat) }, 3,
        { FILE_ENTRY(sequences), FILE_ENTRY(bank), FILE_ENTRY(waves) }
    },
    { "FILE", sizeof(struct UiSoundArchive) - ARCHIVE_OFFSET(file) },
    3, { 0 },
    {
        "SSAR", 0xfeff, 0x0100, sizeof(struct UiSequences), OFFSET(UiSequences, data), 1,
        { "DATA", sizeof(struct UiSequences) - OFFSET(UiSequences, data) },
        OFFSET(UiSequences, bytes), SFX_COUNT,
        {
#define EFFECT(id, seq, volume, channel, priority, player) \
    { OFFSET(SequenceBytes, seq), 0, volume, channel, priority, player, 0 },
#include "effects.inc"
#undef EFFECT
        },
        {
#define TARGET(label) OFFSET(SequenceBytes, label)
#define BLOCK(name, body) { body },
#include "sequences.inc"
#undef BLOCK
#undef TARGET
        }
    },
    { 0 },
    {
        "SBNK", 0xfeff, 0x0100, sizeof(struct UiBank), OFFSET(UiBank, data), 1,
        { "DATA", sizeof(struct UiBank) - OFFSET(UiBank, data) },
        { 0 },
        sizeof(NitroSoundArchive.bank.instruments) / sizeof(u32),
        {
#define EMPTY() 0,
#define INSTRUMENT(name, type, wave, archive, key, a, d, s, r, pan) \
    (type) | (OFFSET(UiBank, programs.name) << 8),
#include "bank.inc"
#undef INSTRUMENT
#undef EMPTY
        },
        {
#define EMPTY()
#define INSTRUMENT(name, type, wave, archive, key, a, d, s, r, pan) \
    { wave, archive, key, a, d, s, r, pan },
#include "bank.inc"
#undef INSTRUMENT
#undef EMPTY
        }
    },
    { 0 },
    {
#include "waves.swar.inc"
    },
    { 0 }
};
