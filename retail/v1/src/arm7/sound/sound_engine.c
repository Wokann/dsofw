#include "sound_driver.h"

enum { ARG_BYTE, ARG_HALF, ARG_LENGTH, ARG_RANDOM, ARG_VARIABLE };

int StepTrack(struct SoundTrack *track, struct SoundPlayer *player)
{
    if (track->waitForChannels) {
        if (track->channels)
            return 0;
        track->waitForChannels = 0;
    }
    if (track->wait > 0) {
        track->wait--;
        if (track->wait > 0)
            return 0;
    }

    CacheSequenceData(track->cursor);
    while (track->wait == 0 && !track->waitForChannels) {
        int type;
        int modified = 0;
        int execute = 1;
        int op = ReadSequenceByte(track);

        /* A skipped command still consumes all of its arguments.
         * 条件不成立时也要读完参数，保持指令流同步。 */
        if (op == 0xa2) {
            op = ReadSequenceByte(track);
            execute = track->condition;
        }
        if (op == 0xa0) {
            op = ReadSequenceByte(track);
            type = ARG_RANDOM;
            modified = 1;
        }
        if (op == 0xa1) {
            op = ReadSequenceByte(track);
            type = ARG_VARIABLE;
            modified = 1;
        }
        if (!(op & 0x80)) {
            int velocity = ReadSequenceByte(track);
            int ticks = ReadSequenceArgument(track, player, modified ? type : ARG_LENGTH);
            int key = op + track->transpose;

            if (!execute)
                continue;
            if (key < 0)
                key = 0;
            else if (key > 127)
                key = 127;
            if (!track->muted)
                PlayTrackNote(track, player, key, velocity, ticks);
            track->portamentoKey = key;
            if (track->noteWait) {
                track->wait = ticks;
                if (!ticks)
                    track->waitForChannels = 1;
            }
            continue;
        }
        switch (op & 0xf0) {
        case 0x80: {
            int value = ReadSequenceArgument(track, player, modified ? type : ARG_LENGTH);
            if (!execute)
                break;
            switch (op) {
            case 0x80: track->wait = value; break;
            case 0x81:
                if (value < 0x10000)
                    track->program = value;
                break;
            }
            break;
        }
        /* Calls and loops share three stack entries.
         * 子程序调用和循环共用三层栈。 */
        case 0x90: {
            u32 offset;
            switch (op) {
            case 0x93: {
                int index = ReadSequenceByte(track);
                struct SoundTrack *other;
                offset = ReadSequenceOffset(track);
                if (!execute)
                    break;
                other = GetPlayerTrack(player, index);
                if (other && other != track) {
                    CloseSoundTrack(other, player);
                    SetTrackCursor(other, track->sequence, offset);
                }
                break;
            }
            case 0x94:
                offset = ReadSequenceOffset(track);
                if (execute)
                    track->cursor = track->sequence + offset;
                break;
            case 0x95:
                offset = ReadSequenceOffset(track);
                if (execute && track->depth < 3) {
                    track->stack[track->depth] = track->cursor;
                    track->depth++;
                    track->cursor = track->sequence + offset;
                }
                break;
            }
            break;
        }
        /* Byte parameters include signed pitch and transpose values.
         * 单字节参数中的弯音和移调按有符号数解释。 */
        case 0xc0:
        case 0xd0: {
            union { unsigned char u; signed char s; } arg;
            arg.u = ReadSequenceArgument(track, player, modified ? type : ARG_BYTE);
            if (!execute)
                break;
            switch (op) {
            case 0xc1: track->volume = arg.u; break;
            case 0xd5: track->expression = arg.u; break;
            case 0xc2: player->volume = arg.u; break;
            case 0xc5: track->bendRange = arg.u; break;
            case 0xc6: track->priority = arg.u; break;
            case 0xc7: track->noteWait = arg.u; break;
            case 0xcf: track->portamentoTime = arg.u; break;
            case 0xca: track->modulation.depth = arg.u; break;
            case 0xcb: track->modulation.speed = arg.u; break;
            case 0xcc: track->modulation.type = arg.u; break;
            case 0xcd: track->modulation.range = arg.u; break;
            case 0xd0: track->attack = arg.u; break;
            case 0xd1: track->decay = arg.u; break;
            case 0xd2: track->sustain = arg.u; break;
            case 0xd3: track->release = arg.u; break;
            case 0xd4:
                if (track->depth < 3) {
                    track->stack[track->depth] = track->cursor;
                    track->loopCount[track->depth] = arg.u;
                    track->depth++;
                }
                break;
            case 0xc8:
                track->tie = arg.u;
                ReleaseTrackChannels(track, player, -1);
                break;
            case 0xc9:
                track->portamentoKey = arg.u + track->transpose;
                track->portamento = 1;
                ReleaseTrackChannels(track, player, -1);
                break;
            case 0xce:
                track->portamento = arg.u;
                ReleaseTrackChannels(track, player, -1);
                break;
            case 0xc3: track->transpose = arg.s; break;
            case 0xc4: track->pitchBend = arg.s; break;
            /* Byte parameters include signed pitch and transpose values.
         * 单字节参数中的弯音和移调按有符号数解释。 */
        case 0xc0: track->pan = arg.u - 64; break;
            }
            break;
        }
        case 0xe0: {
            short value = ReadSequenceArgument(track, player, modified ? type : ARG_HALF);
            if (!execute)
                break;
            switch (op) {
            case 0xe1: player->tempo = value; break;
            case 0xe0: track->modulation.delay = value; break;
            case 0xe3: track->sweepPitch = value; break;
            }
            break;
        }
        /* Variable comparisons update the flag read by the next conditional.
         * 比较指令更新条件标志，供后续条件指令读取。 */
        case 0xb0: {
            int index = ReadSequenceByte(track);
            short value = ReadSequenceArgument(track, player, modified ? type : ARG_HALF);
            short *variable = GetSequenceVariable(player, index);
            if (!execute || !variable)
                break;
            switch (op) {
            case 0xb0: *variable = value; break;
            case 0xb1: *variable += value; break;
            case 0xb2: *variable -= value; break;
            case 0xb3: *variable *= value; break;
            case 0xb4:
                if (value)
                    *variable /= value;
                break;
            case 0xb5:
                /* Signed shift count, magnitude below 32. / 有符号移位量，绝对值须小于 32。 */
                if (value >= 0)
                    *variable = (u32)*variable << value;
                else
                    *variable >>= -value;
                break;
            case 0xb6: {
                int random = NextSoundRandom();

                *variable = (random * (value + 1)) >> 16;
                break;
            }
            case 0xb8: track->condition = (*variable == value); break;
            case 0xb9: track->condition = (*variable >= value); break;
            case 0xba: track->condition = (*variable > value); break;
            case 0xbb: track->condition = (*variable <= value); break;
            case 0xbc: track->condition = (*variable < value); break;
            case 0xbd: track->condition = (*variable != value); break;
            }
            break;
        }
        case 0xf0:
            if (!execute)
                break;
            switch (op) {
            case 0xfd:
                if (track->depth) {
                    track->depth--;
                    track->cursor = track->stack[track->depth];
                }
                break;
            case 0xfc:
                if (track->depth) {
                    unsigned char count = track->loopCount[track->depth - 1];

                    if (count && --count == 0) {
                        track->depth--;
                        break;
                    }
                    track->loopCount[track->depth - 1] = count;
                    track->cursor = track->stack[track->depth - 1];
                }
                break;
            case 0xfe: break;
            case 0xff: return -1;
            }
            break;
        }
    }
    return 0;
}

