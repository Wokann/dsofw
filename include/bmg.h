#ifndef BMG_H
#define BMG_H

/* The same message list defines the strings and their DAT1 offsets.
 * 用同一份消息列表生成字符串及其在 DAT1 中的偏移。 */
#define FIELD(id, text) char item##id[sizeof(UTF8(text))];
#define OFFSET(id, text) ((unsigned long)&((struct MessageText *)0)->item##id),
#define VALUE(id, text) UTF8(text),
#define COUNT(id, text) + 1
#define ROUND32(n) (((n) + 31) & ~31)

struct MessageText {
    char empty;
    MESSAGES(FIELD)
};

enum {
    MessageCount = 0 MESSAGES(COUNT),
    InfoBytes = ROUND32(16 + MessageCount * 4),
    DataBytes = ROUND32(8 + sizeof(struct MessageText))
};

struct MessageBank {
    char magic[8];
    unsigned long size, sections;
    unsigned char encoding, reserved[15];
    char info[4];
    unsigned long infoBytes;
    unsigned short count, entryBytes;
    unsigned long group;
    unsigned long offsets[(InfoBytes - 16) / 4];
    char data[4];
    unsigned long dataBytes;
    union {
        struct MessageText strings;
        unsigned char bytes[DataBytes - 8];
    } payload;
};

const struct MessageBank BANK = {
    "MESGbmg1", sizeof(struct MessageBank), 2, 4, { 0 },
    "INF1", InfoBytes, MessageCount, 4, 0, { MESSAGES(OFFSET) },
    "DAT1", DataBytes, { { 0, MESSAGES(VALUE) } }
};

#endif
