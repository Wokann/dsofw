#include "nitro/mi.h"
#include "room_network.h"

enum { EXPIRY_TAG = 128, SIGNAL_SAMPLES = 6 };

void CancelAlarmsByTag(u32 tag);
void SetAlarmTag(struct TimerAlarm *alarm, u32 tag);
static void ExpireRoom(void *arg);

void InitRoomTable(struct RoomTable *table, int index, int capacity)
{
    int i;

    table->index = index;
    table->count = 0;
    table->capacity = capacity;
    /* Expiry and record updates share this optional listener.
     * 房间过期和记录更新共用这一可选通知。 */
    table->notify = 0;
    if (RoomAlloc) {
        volatile u32 clear;

        table->records = RoomAlloc(capacity * sizeof(*table->records), 32);
        table->alarms = RoomAlloc(capacity * sizeof(*table->alarms), 32);
        clear = 0;
        MIi_CpuClearFast(clear, table->records, capacity * sizeof(*table->records));
        CleanDataCacheRange(table->records, capacity * sizeof(*table->records));
        for (i = 0; i < capacity; i++)
            CreateAlarm(&table->alarms[i]);
    }
}

void FreeRoomTable(struct RoomTable *table)
{
    table->count = 0;
    table->capacity = 0;
    CancelAlarmsByTag(table->index + EXPIRY_TAG);
    if (RoomFree) {
        RoomFree(table->records);
        RoomFree(table->alarms);
    }
}

int UpdateRoomRecord(struct RoomTable *table, int timeout, const u16 *address, u16 marker,
                     u16 signal, const struct ScanDescriptor *scan)
{
    int i;
    u8 sample = signal > 255 ? 255 : signal;

    if (table->count) {
        for (i = 0; i < table->capacity; i++) {
            if (table->records[i].active == 1 &&
                address[0] == table->records[i].address.words[0] &&
                address[1] == table->records[i].address.words[1] &&
                address[2] == table->records[i].address.words[2]) {
                int j, sum;
                u32 mask;

                CancelAlarm(&table->alarms[i]);
                mask = Arm9DisableIrqReturnPriorMask();
                table->records[i].marker = marker;
                /* Replace the oldest sample, then average all six readings.
                 * 覆盖最早的信号采样，再取六次读数的平均值。 */
                sum = 0;
                {
                    u8 next = (u8)(table->records[i].sampleIndex + 1) % SIGNAL_SAMPLES;
                    table->records[i].sampleIndex = next;
                    table->records[i].samples[next] = sample;
                }
                for (j = 0; j < SIGNAL_SAMPLES; j++)
                    sum += table->records[i].samples[j];
                table->records[i].signal = sum / SIGNAL_SAMPLES;
                MIi_CpuCopyFast(scan, &table->records[i].scan, sizeof(*scan));
                CleanDataCacheRange(&table->records[i].scan, sizeof(*scan));
                Arm9RestoreIrqMask(mask);

                SetAlarm(&table->alarms[i], timeout * 33514 / 64, ExpireRoom, &table->records[i]);
                SetAlarmTag(&table->alarms[i], table->index + EXPIRY_TAG);
                return 1;
            }
        }
    }

    for (i = 0; i < table->capacity; i++) {
        if (!table->records[i].active) {
            int j;
            u32 mask = Arm9DisableIrqReturnPriorMask();

        #if FW_REGION == INTL && FW_INTL_VERSION < 3
            table->count++;
        #elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
            table->count = table->count + 1;
        #endif
            table->records[i].active = 1;
            table->records[i].address.words[0] = address[0];
            table->records[i].address.words[1] = address[1];
            table->records[i].address.words[2] = address[2];
            table->records[i].marker = marker;
            table->records[i].table = table;
            table->records[i].sampleIndex = 0;
            /* Seed all six samples with the first reading. / 用首次读数填满六个采样位。 */
            for (j = 0; j < SIGNAL_SAMPLES; j++)
                table->records[i].samples[j] = sample;
            table->records[i].signal = sample;
            MIi_CpuCopyFast(scan, &table->records[i].scan, sizeof(*scan));
            CleanDataCacheRange(&table->records[i].scan, sizeof(*scan));
            Arm9RestoreIrqMask(mask);

            CancelAlarm(&table->alarms[i]);
            SetAlarm(&table->alarms[i], timeout * 33514 / 64, ExpireRoom, &table->records[i]);
            SetAlarmTag(&table->alarms[i], table->index + EXPIRY_TAG);
            if (table->notify)
                table->notify(&table->records[i]);
            return 1;
        }
    }
    return 0;
}

static void ExpireRoom(void *arg)
{
    struct RoomInfo *room = arg;
    struct RoomTable *table = room->table;

    if (room->active == 1) {
    #if FW_REGION == INTL && FW_INTL_VERSION < 3
        table->count--;
    #elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
        table->count = table->count - 1;
    #endif
        room->active = 0;
        if (table->notify)
            table->notify(room);
    }
}

int CountRoomRecords(struct RoomTable *table)
{
    return table->count;
}

struct RoomInfo *GetRoomRecord(struct RoomTable *table, u8 index)
{
    /* V1 allows the end pointer. Callers use indices below capacity.
     * V1 允许返回尾后指针，调用方只遍历有效下标。 */
    if (index > table->capacity)
        return 0;
    return &table->records[index];
}

void CancelRoomExpiry(struct RoomTable *table)
{
    CancelAlarmsByTag(table->index + EXPIRY_TAG);
}

void ClearRoomTable(struct RoomTable *table)
{
    volatile u32 clear;
    u32 size;

    CancelRoomExpiry(table);
    table->count = 0;
    size = table->capacity * sizeof(*table->records);
    clear = 0;
    MIi_CpuClearFast(clear, table->records, size);
    CleanDataCacheRange(table->records, table->capacity * sizeof(*table->records));
}

void SetRoomExpiry(struct RoomTable *table, int timeout)
{
    int i;

    for (i = 0; i < table->capacity; i++) {
        if (table->records[i].active == 1) {
            CancelAlarm(&table->alarms[i]);
            SetAlarm(&table->alarms[i], timeout * 33514 / 64, ExpireRoom, &table->records[i]);
            SetAlarmTag(&table->alarms[i], table->index + EXPIRY_TAG);
        }
    }
}
