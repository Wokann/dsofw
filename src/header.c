#include "firmware_header.h"

/* The packer writes the ROM offsets, checksums and settings index.
 * 打包时由 dsfwtool 写入各组件的 ROM 偏移、校验值和设置区索引。 */
typedef struct {
    struct FirmwarePrefix boot;
    unsigned short unused, wifiCrc, wifiLength;
    unsigned char wifi[0x152];
} FirmwareHeader;

enum {
#if FW_REGION == INTL || defined(COMPACT_256)
    SIZE_FIELD = 0x2000,
#elif FW_REGION == IQUE || FW_REGION == KOR
    SIZE_FIELD = 0x4000,
#endif
    ARM9_ROM_SHIFT = 2, ARM9_RAM_SHIFT = 6,
    ARM7_ROM_SHIFT = 2, ARM7_RAM_SHIFT = 6
};

/* Unconfigured Wi-Fi area. / 未配置的 Wi-Fi 区域。 */
#define FF8  "\xff\xff\xff\xff\xff\xff\xff\xff"
#define FF64 FF8 FF8 FF8 FF8 FF8 FF8 FF8 FF8

const FirmwareHeader header = {
    .boot = {
    #if FW_REGION == INTL
        #if FW_INTL_VERSION < 4
            .id = "MACP",
        #elif defined(NTR)
            .id = "MACg",
        #elif defined(USG)
            .id = "MACh",
        #endif
    #elif FW_REGION == IQUE && defined(NTR)
        .id = "MAC\xc2",
    #elif (FW_REGION == IQUE && defined(USG)) || FW_REGION == KOR
        .id = "MACi",
    #endif
    #ifdef COMPACT_256
        .arm9Ram = (0x02800000 - 0x023F6000) >> (2 + ARM9_RAM_SHIFT),
        .arm7Ram = (0x03810000 - 0x0380E000) >> (2 + ARM7_RAM_SHIFT),
    #else
        .arm9Ram = (0x02800000 - 0x02320000) >> (2 + ARM9_RAM_SHIFT),
        .arm7Ram = (0x03810000 - 0x037FA800) >> (2 + ARM7_RAM_SHIFT),
    #endif
        .shifts = SIZE_FIELD | ARM9_ROM_SHIFT | (ARM9_RAM_SHIFT << 3)
                         | (ARM7_ROM_SHIFT << 6) | (ARM7_RAM_SHIFT << 9),

        /* Build time in BCD. / 编译时间使用 BCD 编码。 */
    #if FW_REGION == INTL
        #if FW_INTL_VERSION == 1
            .minute = 0x07, .hour = 0x11, .day = 0x05, .month = 0x10, .year = 0x04,
            .console = 0xFF, .reserved = 0xFFFF,
            .unknown1 = 0x7EC0, .unknown2 = 0x7E40,
        #elif FW_INTL_VERSION == 2
            .minute = 0x51, .hour = 0x09, .day = 0x26, .month = 0x11, .year = 0x04,
            .console = 0xFF, .reserved = 0xFFFF,
            .unknown1 = 0x7EC0, .unknown2 = 0x7E40,
        #elif FW_INTL_VERSION == 3
            .minute = 0x51, .hour = 0x08, .day = 0x28, .month = 0x02, .year = 0x05,
            .console = 0xFF, .reserved = 0xFFFF,
            .unknown1 = 0x0B51, .unknown2 = 0x0DB3,
        #elif FW_INTL_VERSION == 4
            .minute = 0x48, .hour = 0x14, .day = 0x06, .month = 0x06, .year = 0x05,
            .console = 0xFF, .reserved = 0xFFFF,
            .unknown1 = 0x0B51, .unknown2 = 0x0DB3,
        #elif FW_INTL_VERSION == 5
            .minute = 0x45, .hour = 0x14, .day = 0x07, .month = 0x12, .year = 0x05,
            .console = 0xFF, .reserved = 0xFFFF,
            .unknown1 = 0x0B51, .unknown2 = 0x0DB3,
        #elif FW_INTL_VERSION == 6
            .minute = 0x33, .hour = 0x21, .day = 0x05, .month = 0x02, .year = 0x06,
            .console = 0x20, .reserved = 0xFFFF,
            .unknown1 = 0x0B51, .unknown2 = 0x0DB3,
        #elif FW_INTL_VERSION == 7
            .minute = 0x19, .hour = 0x11, .day = 0x08, .month = 0x03, .year = 0x06,
            .console = 0x20, .reserved = 0xFFFF,
            .unknown1 = 0x0B51, .unknown2 = 0x0DB3,
        #endif
    #elif FW_REGION == IQUE
        #if FW_IQUE_VERSION == 1
            .minute = 0x15, .hour = 0x21, .day = 0x09, .month = 0x06, .year = 0x05,
            .console = 0x43, .reserved = 0xFFFF,
            .unknown1 = 0x0aae, .unknown2 = 0x18a9,
        #elif FW_IQUE_VERSION == 2
            .minute = 0x35, .hour = 0x15, .day = 0x26, .month = 0x04, .year = 0x06,
            .console = 0x63, .reserved = 0xFFFF,
            .unknown1 = 0x0aae, .unknown2 = 0x18a9,
        #endif
    #elif FW_REGION == KOR
        .minute = 0x30, .hour = 0x21, .day = 0x09, .month = 0x11, .year = 0x06,
        #ifdef EXTEND_8_LANGUAGES
            .console = 0x63,
        #else
            .console = 0x35,
        #endif
        .reserved = 0xFFFF,
        .unknown1 = 0x0aed, .unknown2 = 0x12a4,
    #endif
    },
    .unused = 0xFFFF,
    .wifiCrc = 0xFFFF,
    .wifiLength = 0xFFFF,
    .wifi = FF64 FF64 FF64 FF64 FF64 FF8 FF8 "\xff\xff"
};

