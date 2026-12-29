#include "hardware/interrupt.h"
#include "hardware/math.h"
#include "types.h"
#include "nitro/mi.h"
#include "arm9/cache.h"
#include "chat_canvas.h"
#include "ui_sound.h"
#include "chat_sound.h"
#include "dialog.h"
#include "font.h"
#include "input.h"
#include "keyboard.h"

enum {
    WIDTH = 256, HEIGHT = 80,
    LEFT = 24, TOP = 16, RIGHT = 252,
    LINE_HEIGHT = 16,
    TILE_ROW = WIDTH * 8 / 2,
    LINE_BYTES = TILE_ROW * 2,
    CANVAS_BYTES = HEIGHT * WIDTH / 2
};

u16 ChatTilemap[32][32];

#define BG1_SCROLL (*(volatile u32 *)0x04001014)
#define BG2_SCROLL (*(volatile u32 *)0x04001018)

void CleanAndInvalidateDataCacheRange(void *data, u32 size);
void *AllocUiMemory(int size);
int ChatNameIndent(void);
void FillSurfaceRect(struct TextSurface *surface, int left, int top, int right, int bottom, int color);

static inline void ClearBuffer(void *dst, u32 size)
{
    volatile u32 zero = 0;
    MIi_CpuClearFast(zero, dst, size);
}

u16 LastChatCharacter(struct ChatCanvas *canvas);
int StrokeDistance(int x1, int y1, int x2, int y2);
int AxisDistance(int a, int b);
int _s32_div_f(int numerator, int denominator);
int TouchInCanvas(int x, int y);
int CanPlaceGlyph(int x, int y);
int IsCanvasBlank(const void *data, int size);
void TypeChatGlyph(struct ChatCanvas *canvas, u16 ch);
void ResetChatText(struct ChatCanvas *canvas, int x, int y);
void EraseChatGlyph(struct ChatCanvas *canvas, int backspace);
void StampChatBrush(struct ChatCanvas *canvas, int x, int y);

void PlotChatPixel(void *pixels, int x, int y, int color)
{
    if (y - TOP >= 0 && y - TOP < LINE_HEIGHT && x >= LEFT && x < ChatNameIndent() + LEFT)
        return;
    y -= TOP;
    if (y < 0 || y >= HEIGHT || x < LEFT || x >= RIGHT)
        return;

    /* A 4 bpp tile holds 16 halfwords, each covering four horizontal pixels.
     * 每个 4 位色图块占 16 个半字，每个半字对应连续四个像素。 */
    u16 *tile = (u16 *)pixels + ((x >> 3) * 16 + (y >> 3) * (WIDTH * 2));
    int half = (x >> 2) & 1;
    int row = y & 7;
    int index = half + row * 2;
    int nibble = x & 3;
    u16 *p = &tile[index];
    *p = (*p & ~(15 << (nibble * 4))) | (((u8)color & 15) << (nibble * 4));
}

void DrawChatStroke(struct ChatCanvas *canvas, int x1, int y1, int x2, int y2)
{
    int width, height;
    /* The longer axis advances by one pixel, the other uses 12 fractional bits.
     * 沿长轴逐像素步进，短轴保留 12 位小数。 */
    if (AxisDistance(x1, x2) > AxisDistance(y1, y2)) {
        int slope, i, offset;
        if (x1 > x2) {
            int tmp = x1;
            x1 = x2;
            x2 = tmp;
            tmp = y1;
            y1 = y2;
            y2 = tmp;
        }
        width = x2 - x1;
        slope = _s32_div_f((y2 - y1) * 4096, width);
        for (i = 0, offset = 0; i < width; i++, offset += slope)
            StampChatBrush(canvas, x1 + i, y1 + (offset >> 12));
    } else {
        int slope, i, offset;
        if (y1 > y2) {
            int tmp = x1;
            x1 = x2;
            x2 = tmp;
            tmp = y1;
            y1 = y2;
            y2 = tmp;
        }
        /* A stationary pen gives 0/0. The V1 runtime returns zero in this case.
         * 笔尖未移动时分子、分母均为零，V1 的除法例程此时返回零。 */
        height = y2 - y1;
        slope = _s32_div_f((x2 - x1) * 4096, height);
        for (i = 0, offset = 0; i < height; i++, offset += slope)
            StampChatBrush(canvas, x1 + (offset >> 12), y1 + i);
    }
}

void StampChatBrush(struct ChatCanvas *canvas, int x, int y)
{
    int color = 0;
    int size = 1;
    int column, row;

    switch (canvas->tool) {
    case 3:
        size = 4;
        break;
    case 2:
        color = 1;
        size = 2;
        break;
    }
    switch (canvas->shape) {
    case 0:
        PlotChatPixel(canvas->ink.pixels, x, y, color);
        break;
    case 1:
        for (row = 0; row < size; row++) {
            for (column = 0; column < size; column++) {
                PlotChatPixel(canvas->ink.pixels, x - size / 2 + column, y - size / 2 + row, color);
            }
        }
        break;
    }
}

void UpdateChatStroke(struct ChatCanvas *canvas, int unused)
{
    /* Only a press inside the canvas starts a stroke.
     * 只有在画布内落笔才开始一条笔迹。 */
    if (TouchPressed()) {
        if (GetTouchState() == 1 && TouchInCanvas(GetTouchX(), GetTouchY())) {
        #if FW_REGION == INTL && FW_INTL_VERSION < 3
            canvas->drawing = 1;
        #elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
            canvas->flags = canvas->flags | (1 << 8);
        #endif
            StartStrokeSound(canvas->tool == 2 ? SFX_PEN_STROKE : SFX_ERASER_STROKE);
            StampChatBrush(canvas, GetTouchX(), GetTouchY());
        } else if (canvas->drawing) {
            if (TouchInCanvas(GetTouchX(), GetTouchY()))
                UpdateStrokeSound(StrokeDistance(canvas->lastX, canvas->lastY, GetTouchX(), GetTouchY()));
            else
                UpdateStrokeSound(StrokeDistance(0, 0, 0, 0));
            DrawChatStroke(canvas, canvas->lastX, canvas->lastY, GetTouchX(), GetTouchY());
        }
        canvas->lastX = GetTouchX();
        canvas->lastY = GetTouchY();
        canvas->pressed = TouchPressed();
    } else if (canvas->pressed) {
    #if FW_REGION == INTL && FW_INTL_VERSION < 3
        canvas->drawing = 0;
    #elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
        canvas->flags = canvas->flags & ~(1 << 8);
    #endif
        StopStrokeSound();
    }
}

void UploadChatCanvas(struct ChatCanvas *canvas)
{
    CleanDataCacheRange(canvas->display, canvas->bytes);
    LoadSubBg1Tiles(canvas->display, 0, canvas->bytes);
}

void InitChatCanvas(struct ChatCanvas *canvas)
{
    MI_CpuFill8(canvas, 0, sizeof(*canvas));
    canvas->ink.pixels = AllocUiMemory(CANVAS_BYTES);
    canvas->text.pixels = AllocUiMemory(CANVAS_BYTES);
    canvas->scratch.pixels = AllocUiMemory(CANVAS_BYTES);

    InitTextSurface(&canvas->ink.surface, canvas->ink.pixels, WIDTH, HEIGHT, 0, GetDefaultFont());
    InitTextSurface(&canvas->text.surface, canvas->text.pixels, WIDTH, HEIGHT, 0, GetDefaultFont());
    InitTextSurface(&canvas->scratch.surface, canvas->scratch.pixels, WIDTH, HEIGHT, 0, GetDefaultFont());

    canvas->backup = AllocUiMemory(CANVAS_BYTES);
    canvas->display = AllocUiMemory(CANVAS_BYTES);
    canvas->bytes = CANVAS_BYTES;

#if FW_REGION == INTL && FW_INTL_VERSION < 3
    canvas->shape = 1;
    canvas->tool = 2;
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    canvas->flags = (canvas->flags & ~0x000F) | 1;
    canvas->flags = (canvas->flags & ~0x00F0) | (2 << 4);
#endif

    ClearChatCanvas(canvas);
}

void ClearChatCanvas(struct ChatCanvas *canvas)
{
    ClearBuffer(canvas->ink.pixels, canvas->bytes);
    ClearBuffer(canvas->backup, canvas->bytes);
    ClearBuffer(canvas->display, canvas->bytes);
    ClearBuffer(canvas->scratch.pixels, canvas->bytes);
    ResetChatText(canvas, ChatNameIndent() + 5, 1);
}

void PositionChatLayers(void)
{
    /* Nine-bit background offsets wrap at 512. / 背景滚动偏移按 9 位回绕。 */
    BG1_SCROLL = ((-18 & 511) << 16);
    BG2_SCROLL = ((-96 & 511) << 16) | (-22 & 511);
}

void InitChatTilemap(void)
{
    int y, x;
    for (y = 0; y < HEIGHT / 8; y++) {
        for (x = 0; x < WIDTH / 8; x++)
            ChatTilemap[y][x] = x + y * (WIDTH / 8);
    }
    CleanDataCacheRange(ChatTilemap, sizeof(ChatTilemap));
    LoadSubBg1Tilemap(ChatTilemap, 0, sizeof(ChatTilemap));
}

void MergeChatText(u32 *dst, const u32 *src, int bytes)
{
    int i;
    u32 *p = dst;
    for (i = 0; i < (bytes >> 2); i++) {
        *p++ |= *src++;
    }
    CleanAndInvalidateDataCacheRange(dst, bytes);
}

void CycleChatKana(struct ChatCanvas *canvas)
{
    u16 ch = LastChatCharacter(canvas);
    if (GetChatKeyboardPage() == 1 && ch) {
        EraseChatGlyph(canvas, 0);
        TypeChatGlyph(canvas, NextKanaForm(ch));
    }
}

void EraseChatGlyph(struct ChatCanvas *canvas, int backspace)
{
    if (!canvas->line && !canvas->lines[canvas->line].length)
        return;
    if (canvas->lines[canvas->line].length) {
        u16 ch;
        int x;
        canvas->lines[canvas->line].length--;
        ch = canvas->lines[canvas->line].chars[canvas->lines[canvas->line].length];
        int width = GetGlyphAdvance(GetDefaultFont(), ch);
        canvas->lines[canvas->line].x -= width + 1;
        x = canvas->lines[canvas->line].x + LEFT;
        int y = canvas->line * LINE_HEIGHT;
        FillSurfaceRect(&canvas->text.surface, x, canvas->textY + y,
                        x + GetGlyphAdvance(GetDefaultFont(), ch),
                        canvas->textY + y + LINE_HEIGHT, 0);
    }
    /* Replacing a kana stays on this line even when the last glyph is erased.
     * 变换假名时即使删空当前行，也要在原行写回。 */
    if (backspace && !canvas->lines[canvas->line].length && canvas->line)
    #if FW_REGION == INTL && FW_INTL_VERSION < 3
        canvas->line--;
    #elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
        canvas->line = canvas->line - 1;
    #endif
}

void ResetChatText(struct ChatCanvas *canvas, int x, int y)
{
    int i;
    ClearBuffer(canvas->lines, sizeof(canvas->lines));
    ClearBuffer(canvas->text.pixels, canvas->bytes);
    canvas->lines[0].x = x;
    for (i = 1; i < CHAT_LINES; i++)
        canvas->lines[i].x = 3;
    canvas->line = 0;
    canvas->textY = y;
}

int NewChatLine(struct ChatCanvas *canvas)
{
    if (canvas->line == CHAT_LINES - 1)
        return 0;
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    canvas->line++;
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    canvas->line = canvas->line + 1;
#endif
    return 1;
}

void TypeChatGlyph(struct ChatCanvas *canvas, u16 ch)
{
    u16 width = GetGlyphAdvance(GetDefaultFont(), ch);
    u16 left = GetGlyphLeft(GetDefaultFont(), ch);
    if (width + canvas->lines[canvas->line].x > 225 && !NewChatLine(canvas))
        return;

    canvas->lines[canvas->line].chars[canvas->lines[canvas->line].length++] = ch;
    DrawCharacter(GetDefaultFont(), &canvas->text.surface,
                  canvas->lines[canvas->line].x + LEFT - left,
                  canvas->textY + canvas->line * LINE_HEIGHT, ch, 1);
    canvas->lines[canvas->line].x += width + 1;
}

void ChangeChatVoicing(struct ChatCanvas *canvas)
{
    u16 ch = LastChatCharacter(canvas);
    if (ch) {
        u16 replacement = ToggleVoicedKana(ch);
        if (replacement != ch) {
            EraseChatGlyph(canvas, 0);
            TypeChatGlyph(canvas, replacement);
        }
    }
}

void ChangeChatSemiVoicing(struct ChatCanvas *canvas)
{
    u16 ch = LastChatCharacter(canvas);
    if (ch) {
        u16 replacement = ToggleSemiVoicedKana(ch);
        if (replacement != ch) {
            EraseChatGlyph(canvas, 0);
            TypeChatGlyph(canvas, replacement);
        }
    }
}

void ChangeChatKanaSize(struct ChatCanvas *canvas)
{
    u16 ch = LastChatCharacter(canvas);
    if (ch) {
        u16 replacement = ToggleSmallKana(ch);
        if (replacement != ch) {
            EraseChatGlyph(canvas, 0);
            TypeChatGlyph(canvas, replacement);
        }
    }
}

void HandleChatKey(struct ChatCanvas *canvas, int key)
{
    if (key <= 0)
        return;
    switch (key) {
    case 10:
        NewChatLine(canvas);
        break;
    case 8:
        EraseChatGlyph(canvas, 1);
        break;
    case 7:
        ChangeChatVoicing(canvas);
        break;
    case 9:
        ChangeChatSemiVoicing(canvas);
        break;
    case 11:
        ChangeChatKanaSize(canvas);
        break;
    default:
        TypeChatGlyph(canvas, key);
        break;
    }
}

void PlaceChatGlyph(struct ChatCanvas *canvas, u16 ch, int px, int py)
{
    int x, y;
    x = px - GetGlyphAdvance(GetDefaultFont(), ch) / 2 - 1;
    y = py - 8;
    if (CanPlaceGlyph(x, y)) {
        MergeChatText(canvas->ink.pixels, canvas->text.pixels, canvas->bytes);
        ResetChatText(canvas, x - LEFT, y - TOP);
        TypeChatGlyph(canvas, ch);
        PlayUiSound(SFX_TYPE_GLYPH);
    }
}

u8 *TrimChatLines(u8 *pixels, int *lines, int reserveName)
{
    int indent = (((ChatNameIndent() & ~7) + LEFT) / 8) * 32;

    /* Clear the name area in the first two tile rows before trimming blank lines.
     * 裁去空白行前，先清除头两排图块中的昵称区域。 */
    if (reserveName) {
        ClearBuffer(pixels, indent);
        ClearBuffer(pixels + TILE_ROW, indent);
    }
    *lines = CHAT_LINES;
    while (IsCanvasBlank(pixels, LINE_BYTES) && *lines) {
        pixels += LINE_BYTES;
        (*lines)--;
    }
    if (*lines == 0)
        return 0;
    if (*lines >= 1) {
        while (IsCanvasBlank(pixels + (*lines - 1) * LINE_BYTES, LINE_BYTES))
            (*lines)--;
        if (reserveName && (!IsCanvasBlank(pixels, indent) || !IsCanvasBlank(pixels + TILE_ROW, indent))) {
            (*lines)++;
            pixels -= LINE_BYTES;
        }
    }
    return pixels;
}

int IsCanvasBlank(const void *data, int size)
{
    const u32 *p = data;
    size = (size + 3) >> 2;
    while (size--) {
        if (*p)
            return 0;
        p++;
    }
    return 1;
}

int CanPlaceGlyph(int x, int y)
{
    if (x >= LEFT && x < RIGHT - 14 && y >= 18 && y < 84) {
        if (y < 34 && x < LEFT + ChatNameIndent())
            return 0;
        return 1;
    }
    return 0;
}

int TouchInCanvas(int x, int y)
{
    if (x >= LEFT && x < RIGHT && y >= 18 && y < 98) {
        if (y < 34 && x < LEFT + ChatNameIndent())
            return 0;
        return 1;
    }
    return 0;
}

int AxisDistance(int a, int b)
{
    if (a > b)
        return a - b;
    return b - a;
}

int StrokeDistance(int x1, int y1, int x2, int y2)
{
    int dx = x2 - x1;
    int dy = y2 - y1;
    u16 ime = REG_IME;

    /* The ARM9 square-root unit receives the squared distance.
     * 把距离平方交给 ARM9 的硬件开方单元。 */
    REG_IME = 0;
    REG_SQRT_PARAM_L = dx * dx + dy * dy;
    (void)REG_IME;
    REG_IME = ime;
    while (REG_SQRTCNT & 0x8000) {}
    return REG_SQRT_RESULT;
}

u16 LastChatCharacter(struct ChatCanvas *canvas)
{
    if (canvas->lines[canvas->line].length == 0) {
        return 0;
    } else {
        return canvas->lines[canvas->line].chars[canvas->lines[canvas->line].length - 1];
    }
}

void CheckCanvasTouch(struct ChatCanvas *canvas)
{
    if (!canvas->drawing || TouchInCanvas(GetTouchX(), GetTouchY())) {
        canvas->outsideFrames = 0;
    } else if (canvas->outsideFrames < 60) {
    #if FW_REGION == INTL && FW_INTL_VERSION < 3
        if (++canvas->outsideFrames == 60)
    #elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
        canvas->outsideFrames = canvas->outsideFrames + 1;
        if (canvas->outsideFrames == 60)
    #endif
            InitInputState();
    }
}
