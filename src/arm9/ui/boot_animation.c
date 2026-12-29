#include "nitro/mi.h"
#include "sprite.h"
#include "boot_animation.h"
#include "cell_layouts.h"
#ifdef EXTEND_8_LANGUAGES
#include "boot_menu.h"
#include "user_settings.h"
#endif

#define MAIN_BLEND ((volatile unsigned long *)0x04000050)
#define MAIN_ALPHA (*(volatile unsigned short *)0x04000052)

extern const short BootCells[20];

void SetAlphaBlend(volatile unsigned long *control, unsigned first, unsigned second, unsigned eva, unsigned evb);
void PlayBootChime(void);
void DrawCardLogo(int x, int y, int palette);

static void DrawScaledBootCell(int index, int x, int y, int palette, fx32 scale);
static void SampleBootTrack(struct BootTrack *track, unsigned frame);
static int InterpolateBootValue(int frame, int start, fx32 a, fx32 curve, int end, fx32 b);

static int InterpolateBootValue(int frame, int start, fx32 a, fx32 curve, int end, fx32 b)
{
    /* Q12 linear blend plus curve * (1 - t²) * (b - a).
     * 在线性插值上追加曲线偏移，各项按 12 位小数计算。 */
    int t = ((frame - start) << 12) / (end - start);
    int s = 4096 - t;
    int left = MultiplyFixed(s, a);
    int adjustment = MultiplyFixed(MultiplyFixed(MultiplyFixed(s, 4096 + t), curve), b - a);
    return MultiplyFixed(t, b) + adjustment + left;
}

static void SampleBootTrack(struct BootTrack *track, unsigned frame)
{
    struct Keyframe *a = 0, *b = 0;
    unsigned j;
    int i;

    /* Find the two keys bracketing this frame. Palette changes are always linear.
     * 寻找当前帧两侧的关键帧，色板编号始终按线性方式插值。 */
    for (j = 0; j < track->count; j++)
        if (track->keys[j].frame <= frame)
            a = &track->keys[(long)j];
    for (i = track->count - 1; i >= 0; i--)
        if (track->keys[i].frame > frame)
            b = &track->keys[(long)i];

    if (!a) {
        for (i = 0; i < CHANNELS; i++)
            track->value[i] = track->keys[0].value[i];
    } else if (!b) {
        for (i = 0; i < CHANNELS; i++)
            track->value[i] = track->keys[track->count - 1L].value[i];
    } else {
        for (i = 0; i < CHANNELS; i++) {
            int curve = i == PALETTE ? 0 : a->curve;
            track->value[i] = InterpolateBootValue(frame, a->frame, a->value[i], curve,
                                                   b->frame, b->value[i]);
        }
    }
}

#ifdef EXTEND_8_LANGUAGES
/* Match the sprite bank to the intro tracks. / 开机图块与动画轨道使用同一语言。 */
const void *GetBootLogoCells(void)
{
    if (BootMenu.language == CHINESE)
        return &IQueDownloadCells;
    return &DownloadCells;
}
#endif

static void DrawScaledBootCell(int index, int x, int y, int palette, fx32 scale)
{
    struct SpriteMatrix matrix;
    union Sprite sprite;
    const struct CellLayout *layout = (const struct CellLayout *)&CellLayouts.card;
    const struct CellEntry *entry = &layout->entries[index];
    const struct CellPart *parts = GetCellParts(GetBootLogoCells(), entry->cell);
    const struct CellInfo *cell = GetCellInfo(GetBootLogoCells(), entry->cell);
    int count = GetCellPartCount(GetBootLogoCells(), entry->cell);
    int i;

    x += ResolveCellX(entry->x, cell->width);
    y += ResolveCellY(entry->y, cell->height);
    if (scale) {
        matrix.xx = matrix.yy = scale;
        matrix.xy = matrix.yx = 0;
        for (i = 0; i < count; i++, parts++) {
            unsigned tile = parts->tile;
            unsigned shape = parts->sprite.attr.shape << 14;
            shape |= (unsigned)parts->sprite.attr.size << 30;
            int sx = x + parts->sprite.attr.x - cell->width / 2;
            int sy = y + parts->sprite.attr.y - cell->height / 2;
            sprite.words[0] = (((sx & 0x1ff) << 16) | (shape | (sy & 0xff))) | 0x300;
            sprite.halves[2] = (palette << 12) | tile;
            AppendSprite(GetMainSpriteList(), &sprite, &matrix);
        }
    }
}

void DrawBootAnimation(struct BootAnimation *anim, int showCard)
{
    int i;
    for (i = 0; i < 20; i++) {
        struct BootTrack *track = &anim->tracks[i];
        int palette = track->value[PALETTE] >> 12;
        if (palette < 0)
            palette = 0;
        else if (palette >= 15)
            palette = 14;
        if (track->count && palette) {
            int x = DivideSigned(track->value[POS_X] + 0x800, 0x1000);
            int y = DivideSigned(track->value[POS_Y] + 0x800, 0x1000);
            if (i < 12) {
                int cell = BootCells[i];
                if (cell == 11) {
                    if (showCard) {
                        DrawCardLogo(x + 14, y + 7, palette);
                        DrawCellPalette(GetMainSpriteList(), GetBootLogoCells(),
                                        &CellLayouts.card, cell, x, y, palette);
                    }
                } else {
                    DrawCellPalette(GetMainSpriteList(), GetBootLogoCells(),
                                    &CellLayouts.card, cell, x, y, palette);
                }
            } else {
                DrawScaledBootCell(BootCells[i], x, y, palette, Reciprocal(track->value[SCALE]));
            }
        }
    }
}

void InitBootAnimation(struct BootAnimation *anim)
{
    const unsigned char *src = (const unsigned char *)&BootSequence;
    int offset = 0;
    int i;

#ifdef EXTEND_8_LANGUAGES
    if (BootMenu.language == CHINESE)
        src = (const unsigned char *)&IQueBootSequence;
#endif

    /* Each track starts with a halfword count, then eight bytes per key.
     * 每条轨道以 16 位关键帧数开头，每帧 8 字节。 */
    for (i = 0; i < 20; i++) {
        struct BootTrack *track = &anim->tracks[i];
        unsigned j;
        track->count = *(const unsigned short *)(src + offset);
        offset += 2;
        for (j = 0; j < track->count; j++) {
            struct Keyframe *key = &track->keys[j];
            struct BootKey packed;
            MIi_CpuCopy16(src + offset, &packed, sizeof(packed));
            offset += sizeof(packed);
            key->frame = packed.frame;
            key->curve = (packed.curve << 12) >> 4;
            key->value[POS_X] = packed.x * 4096;
            key->value[POS_Y] = packed.y * 4096;
            key->value[PALETTE] = packed.palette << 12;
            key->value[SCALE] = (packed.scale << 12) >> 4;
        }
        track->value[POS_X] = 0;
        track->value[POS_Y] = 0;
        track->value[PALETTE] = 0;
        track->value[SCALE] = 0;
    }
    anim->frame = 0;
    anim->fadeFrame = 0;
    anim->fading = 0;
}

void UpdateBootAnimation(struct BootAnimation *anim)
{
    int i;
    for (i = 0; i < 20; i++)
        SampleBootTrack(&anim->tracks[i], anim->frame);
    if (anim->frame < 120)
        anim->frame++;
    if (anim->frame == 29)
        PlayBootChime();
    if (anim->fading) {
    #if FW_REGION == INTL && FW_INTL_VERSION < 3
        anim->fadeFrame++;
    #elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
        anim->fadeFrame = (unsigned)anim->fadeFrame + 1;
    #endif
        if (anim->fadeFrame <= 15) {
            int alpha = anim->fadeFrame * 16 / 15;
            MAIN_ALPHA = (16 - alpha) | (alpha << 8);
        }
    }
}

void FadeBootAnimation(struct BootAnimation *anim)
{
    anim->fading = 1;
    SetAlphaBlend(MAIN_BLEND, 16, 32, 16, 0);
}
