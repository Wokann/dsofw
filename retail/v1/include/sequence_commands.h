#ifndef SEQUENCE_COMMANDS_H
#define SEQUENCE_COMMANDS_H

/* The player reads little-endian offsets and variable-length wait times.
 * 播放器使用小端偏移和变长等待时间。 */
#define LOW_BYTE(x)       ((x) & 0xff)
#define HALFWORD(x)       LOW_BYTE(x), LOW_BYTE((x) >> 8)
#define ADDRESS(label)    HALFWORD(TARGET(label)), LOW_BYTE(TARGET(label) >> 16)
#define NOTE(k, v, ticks) (k), (v), (ticks),
#define REST(n)           0x80, (n),
#define REST_LONG(n)      0x80, 0x80 | ((n) >> 7), (n) & 0x7f,
#define REST_EXT(n)       0x80, 0x80 | ((n) >> 14), 0x80 | (((n) >> 7) & 0x7f), (n) & 0x7f,
#define PROGRAM(id)       0x81, (id),
#define OPEN_TRACK(t, l)  0x93, (t), ADDRESS(l),
#define JUMP(label)       0x94, ADDRESS(label),
#define CALL(label)       0x95, ADDRESS(label),
#define PROGRAM_VAR(id)   0xa1, 0x81, (id),
#define SET_VAR(id, x)    0xb0, (id), HALFWORD(x),
#define PAN(x)            0xc0, (x),
#define VOLUME(x)         0xc1, (x),
#define PITCH_BEND(x)     0xc4, LOW_BYTE(x),
#define NOTE_WAIT(x)      0xc7, (x),
#define TIE(x)            0xc8, (x),
#define PORTAMENTO_KEY(x) 0xc9, (x),
#define PORTAMENTO(x)     0xce, (x),
#define LOOP_START(n)     0xd4, (n),
#define MOD_DELAY(n)      0xe0, HALFWORD(n),
#define TEMPO(n)          0xe1, HALFWORD(n),
#define LOOP_END()        0xfc,
#define RETURN()          0xfd,
#define TRACK_MASK(mask)  0xfe, HALFWORD(mask),
#define END()             0xff,

#endif
