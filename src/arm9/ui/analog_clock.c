#include "graphics_resources.h"
#include "cell_layouts.h"
#include "font.h"
#include "graphics_load.h"
#include "rtc.h"
#include "ui_controls.h"
#include "ui_sound.h"
#include "user_settings.h"
#include "fixed_math.h"

#define MAIN_OBJ_TILES ((u8 *)0x06400000)

static struct Time PreviousTime;

int GetPanelOffset(void);
void ReadCurrentTime(struct Time *time);
void DrawSurfaceLine(struct TextSurface *surface, int x1, int y1, int x2, int y2, int color);

/* One revolution in 60 steps, with 12 fractional bits per sample.
 * 每圈 60 格，正余弦采样值保留 12 位小数。 */
static short HandSine[60] = {
        0,   426,   848,  1261,  1666,  2046,  2405,  2737,  3043,  3312,
     3545,  3739,  3895,  4006,  4073,  4096,  4074,  4007,  3897,  3745,
     3548,  3316,  3048,  2746,  2410,  2052,  1671,  1273,   854,   433,
        6,  -420,  -848, -1261, -1660, -2041, -2405, -2737, -3039, -3309,
    -3545, -3739, -3893, -4005, -4073, -4096, -4074, -4008, -3897, -3745,
    -3551, -3320, -3048, -2746, -2415, -2057, -1671, -1273,  -861,  -439,
};

static short HandCosine[60] = {
     4096,  4074,  4007,  3897,  3742,  3548,  3316,  3048,  2741,  2410,
     2052,  1671,  1267,   854,   433,     6,  -426,  -848, -1261, -1660,
    -2046, -2405, -2737, -3039, -3312, -3545, -3739, -3893, -4006, -4073,
    -4096, -4074, -4007, -3897, -3745, -3551, -3316, -3048, -2746, -2415,
    -2052, -1671, -1273,  -861,  -433,    -6,   420,   842,  1261,  1660,
     2041,  2399,  2737,  3039,  3309,  3542,  3739,  3893,  4005,  4072,
};

#define DrawHand(index, length, palette, tile) do { \
    fx32 sy = Reciprocal((length) << 12); \
    MTX_Scale22_(&scale, Reciprocal(1 << 12), sy); \
    MatrixRotate(&rotate, HandSine[index], HandCosine[index]); \
    MatrixConcat(&scale, &rotate, &matrix); \
    sprite.words[0] = OBJ_64x64 | 0x300 | ((GetPanelOffset() + 32) & 0xff); \
    sprite.halves[2] = ((palette) << 12) | (tile); \
    AppendSprite(GetMainSpriteList(), &sprite, &matrix); \
} while (0)

void InitClockHands(void)
{
    struct TextSurface surface;
    u8 *tiles = MAIN_OBJ_TILES;

    /* The alarm and regular hands use separate 64x64 OBJ tiles.
     * 闹钟指针与普通指针分别使用一组 64×64 OBJ 图块。 */
    InitTextSurface(&surface, tiles + 0x1f000, 64, 64, 0, 0);
    DrawSurfaceLine(&surface, 31, 32, 31, 28, 7);
    DrawSurfaceLine(&surface, 32, 32, 32, 28, 7);
    InitTextSurface(&surface, tiles + 0x1f800, 64, 64, 0, 0);
    DrawSurfaceLine(&surface, 31, 32, 31, 28, 8);
    DrawSurfaceLine(&surface, 32, 32, 32, 28, 8);
    ReadCurrentTime(&PreviousTime);
}

void UpdateAnalogClock(void)
{
    struct SpriteMatrix rotate, scale, matrix;
    struct Time time;
    union Sprite sprite;
    int hour, alarm;

    ReadCurrentTime(&time);
    if (time.minute == 0 && PreviousTime.minute != 0)
        PlayUiSound(SFX_CLOCK_HOUR);
    else if (time.second == 0 && PreviousTime.second != 0)
        PlayUiSound(SFX_CLOCK_MINUTE);
    else if (time.second != PreviousTime.second)
        PlayUiSound(SFX_CLOCK_SECOND);
    PreviousTime = time;

    /* Advance the hour hand one tick every 12 minutes. / 时针每 12 分钟前进一格。 */
    hour = time.minute / 12 + time.hour % 12 * 5;
    DrawCell(GetMainSpriteList(), &MenuCells, &CellLayouts.clock, 13, 0, GetPanelOffset());

    DrawHand(time.second, 9, 15, 0x3f0);
    DrawHand(time.minute, 8, 2, 0x3f0);
    DrawHand(hour, 6, 2, 0x3f0);
    const struct AlarmSettings *settings = &USER_SETTINGS->alarm;
    alarm = settings->minute / 12 + settings->hour % 12 * 5;
    DrawHand(alarm, 4, 5, 0x3e0);
}
