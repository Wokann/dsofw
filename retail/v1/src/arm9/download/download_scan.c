#include "nitro/mi.h"
#include "hardware/interrupt.h"
#include "types.h"
#include "download_list.h"
#include "layout.h"

static struct {
    const struct Beacon *current;
    unsigned char reserved[28];
} ScanState;
static struct ScanDescriptor Descriptor;
static struct DownloadScan Scan;

static void SetScanSsid(struct ScanDescriptor *desc, u32 group);
void SelectScanAddress(const u16 *bssid);
void SetScanPeriod(u16 duration);
void EnableChannelScan(int enabled);
static void ClearDownloadHost(int slot);
static void ResumeChannelScan(void);
static void FocusDownloadHost(int slot);
static void CopyHostPlayers(int slot);
static void CopyHostInfo(int slot);
static void ExpireScanAddress(const u16 *bssid);
static void CheckPlayerVersion(int slot);
static void CheckHostVersion(int slot);
static void CheckHostSession(const struct ScanDescriptor *desc, int slot);

int GetScanIndex(void);
const struct ScanDescriptor *GetScanResult(int index);
u16 ScanChecksum(const u16 *data, int bytes);
static int ValidScanDescriptor(const struct ScanDescriptor *desc);
static int FindDownloadHost(const struct ScanDescriptor *desc, ScanNotification notify);
static void AnnounceDownloadHost(int slot, ScanNotification notify);
static void ApplyScanDescriptor(const struct ScanDescriptor *desc, int slot, u16 signal);

const struct DownloadScan *GetLiveDownloadScan(void)
{
    return &Scan;
}

void InitDownloadScan(void)
{
    volatile u32 zero = 0;
    MIi_CpuClearFast(zero, &Scan, sizeof(Scan));
    Scan.step = 1;
}

int UpdateDownloadScan(ScanNotification notify, u16 signal)
{
    const struct ScanDescriptor *desc = GetScanResult(GetScanIndex());

    int slot;

    if (!ValidScanDescriptor(desc))
        return 0;
    MIi_CpuCopy16(desc, &Descriptor, sizeof(Descriptor));
    desc = &Descriptor;
    ScanState.current = &Descriptor.beacon;
    if (ScanChecksum(&ScanState.current->checksum, 104) != 0)
        return 0;
    slot = FindDownloadHost(desc, notify);
    if (slot < 0)
        return 0;
    ApplyScanDescriptor(desc, slot, signal);
    AnnounceDownloadHost(slot, notify);
    return 1;
}

static int ValidScanDescriptor(const struct ScanDescriptor *desc)
{
    if ((desc->game.flags & 2) == 0 || desc->game.version != 1)
        return 0;
    return 1;
}

static void SetScanSsid(struct ScanDescriptor *desc, u32 group)
{
    desc->header.ssidLength = 32;
    desc->header.ssid[0] = group;
    desc->header.ssid[1] = (group & 0xffff0000) >> 16;
    desc->header.ssid[2] = desc->game.session;
}

static int FindDownloadHost(const struct ScanDescriptor *desc, ScanNotification notify)
{
    int i = 0, j;
    int occupied = Scan.occupied;

    for (; i < HOSTS; i++) {
        if ((occupied & (1 << i)) && ScanState.current->group == Scan.hosts[i].group) {
            for (j = 0; j < 3; j++) {
                if (desc->header.bssid[j] != Scan.hosts[i].scan.header.bssid[j])
                    break;
            }
            if (j == 3 && ScanState.current->fileId == Scan.hosts[i].fileId) {
                if (!(Scan.complete & (1 << i)))
                    FocusDownloadHost(i);
                return i;
            }
        }
    }
    for (i = 0; i < HOSTS; i++) {
        if (!(occupied & (1 << i))) {
            MIi_CpuCopy16(desc, &Scan.hosts[i].scan, sizeof(*desc));
            Scan.hosts[i].infoVersion = ScanState.current->infoVersion;
            Scan.occupied |= (u16)(1 << i);
            FocusDownloadHost(i);
            return i;
        }
    }
    if (notify)
        notify(4, 0, 0);
    return -1;
}

static void AnnounceDownloadHost(int slot, ScanNotification notify)
{
    if (Scan.hosts[slot].fragments == Scan.hosts[slot].expectedFragments &&
        Scan.hosts[slot].fragments && Scan.hosts[slot].playerMask &&
        Scan.hosts[slot].receivedMask == Scan.hosts[slot].playerMask) {
        if (!(Scan.complete & (1 << slot))) {
            Scan.complete |= 1 << slot;
            Scan.mask |= 1 << slot;
            ResumeChannelScan();
            if (notify)
                notify(1, &Scan.hosts[slot], slot);
        }
    } else {
        if (Scan.complete & (1 << slot)) {
            Scan.complete ^= 1 << slot;
            if (notify)
                notify(2, &Scan.hosts[slot], slot);
        }
    }
}

void ExpireDownloadHosts(ScanNotification notify, int event)
{
    int i;
    int resume = 0;

    for (i = 0; i < HOSTS; i++) {
        u16 bit = 1 << i;
        if (Scan.occupied & bit) {
            Scan.hosts[i].lifetime -= Scan.step;

            if (Scan.hosts[i].lifetime < 0) {
                Scan.hosts[i].lifetime = 0;
                if ((Scan.complete & bit) && notify)
                    notify(3, 0, i);
                if (Scan.focused & bit)
                    resume = 1;
                Scan.occupied &= ~bit;
                RemoveDownloadHost(i);
            }
        }
    }
    if (Scan.focused && Scan.timeout > 0) {
        Scan.timeout -= Scan.step;
        if (Scan.timeout < 0)
            resume = 1;
        else if (event == 5) {
            if (++Scan.misses > 4)
                resume = 1;
        } else {
            Scan.misses = 0;
        }
    }
    if (resume) {
        Scan.timeout = 0;
        ResumeChannelScan();
    }
}

static void ApplyScanDescriptor(const struct ScanDescriptor *desc, int slot, u16 signal)
{
    CheckHostSession(desc, slot);
    CheckHostVersion(slot);
    CheckPlayerVersion(slot);

    {
        if (ScanState.current->sequence == Scan.hosts[slot].sequence) {
            if (++Scan.hosts[slot].repeats > 3) {
                Scan.hosts[slot].lifetime = 0;
                ExpireScanAddress(Scan.hosts[slot].scan.header.bssid);
                return;
            }
        } else {
            Scan.hosts[slot].repeats = 0;
        }
    }
    Scan.hosts[slot].sequence = ScanState.current->sequence;
    Scan.hosts[slot].lifetime = 6001;
    Scan.hosts[slot].group = ScanState.current->group;
    Scan.hosts[slot].fileId = ScanState.current->fileId;
    Scan.hosts[slot].signal = signal;
    SetScanSsid(&Scan.hosts[slot].scan, Scan.hosts[slot].group);
    if (ScanState.current->type == 2)
        CopyHostPlayers(slot);
    else
        CopyHostInfo(slot);
}

static void CheckHostSession(const struct ScanDescriptor *desc, int slot)
{
    if (desc->game.session != Scan.hosts[slot].scan.game.session) {
        ClearDownloadHost(slot);
        MIi_CpuCopy16(desc, &Scan.hosts[slot].scan, sizeof(*desc));
        FocusDownloadHost(slot);
    }
}

static void CheckHostVersion(int slot)
{
    if (ScanState.current->infoVersion != Scan.hosts[slot].infoVersion) {
        ClearDownloadHost(slot);
        FocusDownloadHost(slot);
        Scan.hosts[slot].infoVersion = ScanState.current->infoVersion;
    }
}

static void CheckPlayerVersion(int slot)
{
    if (ScanState.current->playerVersion != Scan.hosts[slot].playerVersion)
        FocusDownloadHost(slot);
}

static void ExpireScanAddress(const u16 *bssid)
{
    int i, j;

    for (i = 0; i < HOSTS; i++) {
        if (Scan.occupied & (1 << i)) {
            const u16 *a = bssid;
            const u16 *b = Scan.hosts[i].scan.header.bssid;
            for (j = 0; j < 3; j++) {
                if (*a++ != *b++)
                    break;
            }
            if (j == 3)
                Scan.hosts[i].lifetime = 0;
        }
    }
}

static void CopyHostInfo(int slot)
{
    struct DownloadHost *host = &Scan.hosts[slot];
    unsigned char *dst;
    unsigned char *end = &host->players;

    if (host->infoVersion == ScanState.current->infoVersion &&
        (host->fragments & (1 << ScanState.current->data.info.index)))
        return;
    if (ScanState.current->type == 0)
        dst = (unsigned char *)host;
    else
        dst = (unsigned char *)host + OFFSET(DownloadHost, profileHeader);
    dst += ScanState.current->data.info.index * 98;
    if (dst + ScanState.current->data.info.size > end)
        return;
    MIi_CpuCopy16(ScanState.current->data.info.bytes, dst, ScanState.current->data.info.size);
    host->type = ScanState.current->type;

    host->fragments |= 1 << ScanState.current->data.info.index;
    host->expectedFragments = (1 << ScanState.current->data.info.count) - 1;
}

static void CopyHostPlayers(int slot)
{
    struct DownloadHost *host = &Scan.hosts[slot];
    unsigned i;

    if (host->playerVersion != ScanState.current->playerVersion) {
        /* Consecutive updates invalidate only the changed players.
         * 版本号连续时只清除变动的玩家，跳号则清空成员列表。 */
        if ((unsigned char)(host->playerVersion + 1) == ScanState.current->playerVersion) {
            int j;
            for (j = 0; j < 15; j++) {
                if (ScanState.current->data.players.changed & (2 << j)) {
                    volatile u16 zero = 0;
                    MIi_CpuClear16(zero, &host->members[j], sizeof(struct ScanPlayer));
                }
            }
            host->receivedMask &= ~ScanState.current->data.players.changed;
            Scan.complete &= ~(1 << slot);
        } else {
            volatile u16 zero = 0;
            MIi_CpuClear16(zero, host->members, sizeof(host->members));
            host->receivedMask = 0;
            Scan.complete &= ~(1 << slot);
        }
        host->playerVersion = ScanState.current->playerVersion;
    } else if (host->receivedMask == ScanState.current->data.players.mask) {
        return;
    }
    host->players = ScanState.current->data.players.count;
    host->playerMask = ScanState.current->data.players.mask;
    host->changedMask = ScanState.current->data.players.changed;
    host->receivedMask |= 1;
    for (i = 0; i < 4; i++) {
        const struct ScanPlayer *player = &ScanState.current->data.players.entries[i];
        int id = player->id;
        if (!id)
            continue;
        MIi_CpuCopy16(player, &host->members[id - 1], sizeof(*player));
        host->receivedMask |= 1 << id;
    }
}

static void FocusDownloadHost(int slot)
{
    if (!Scan.focused) {
        SetScanPeriod(220);
        Scan.step = 22;
        EnableChannelScan(0);
        SelectScanAddress(Scan.hosts[slot].scan.header.bssid);
        Scan.focused = 1 << slot;
        Scan.timeout = 801;
    }
}

static void ResumeChannelScan(void)
{
    if (Scan.focused) {
        EnableChannelScan(1);
        SelectScanAddress(0);
        SetScanPeriod(10);
        Scan.step = 1;
        Scan.focused = 0;
        Scan.misses = 0;
    }
}

void RemoveDownloadHost(int slot)
{
    volatile u16 zero;

    Scan.mask &= ~(1 << slot);
    Scan.complete &= ~(1 << slot);
    zero = 0;
    MIi_CpuClear16(zero, &Scan.hosts[slot], sizeof(struct DownloadHost));
}

/* Keep the scan descriptor when only the advertised content changes.
 * 广播内容更新时保留扫描描述符。 */
static void ClearDownloadHost(int slot)
{
    volatile u16 zero;

    Scan.mask &= ~(1 << slot);
    Scan.complete &= ~(1 << slot);
    Scan.hosts[slot].fragments = 0;
    Scan.hosts[slot].expectedFragments = 0;
    Scan.hosts[slot].receivedMask = 0;
    Scan.hosts[slot].signal = 0;
    zero = 0;
    MIi_CpuClear16(zero, &Scan.hosts[slot], OFFSET(DownloadHost, scan));
}
