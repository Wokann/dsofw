#ifndef CHAT_CANVAS_H
#define CHAT_CANVAS_H

#include "graphics_load.h"
#include "text_data.h"

/* Each of the five lines tracks both its character count and the next pixel column.
 * 五行文字分别保存字符数与下一个字形的横坐标。 */
enum { CHAT_LINES = 5 };

struct ChatLine {
    u16 chars[128];
    u16 length, x;
};

struct ChatCanvas {
    struct {
        struct TextSurface surface;
        u32 *pixels;
    } ink, text, scratch;
    u32 *backup, *display;
    int bytes;
    union {
        struct {
            u16 shape : 4;
            u16 tool : 4;
            u16 drawing : 1;
            u16 : 7;
        };
        u16 flags;
    };
    u16 field4A;
    u16 lastX, lastY, pressed;
    u16 field52, field54;
    struct ChatLine lines[CHAT_LINES];
    u16 line, textY, outsideFrames;
};

void InitChatTilemap(void);
void PositionChatLayers(void);
void PlaceChatGlyph(struct ChatCanvas *canvas, u16 ch, int px, int py);
void CheckCanvasTouch(struct ChatCanvas *canvas);
void InitChatCanvas(struct ChatCanvas *canvas);
void HandleChatKey(struct ChatCanvas *canvas, int key);
void UploadChatCanvas(struct ChatCanvas *canvas);
void UpdateChatStroke(struct ChatCanvas *canvas, int unused);
void MergeChatText(u32 *dst, const u32 *src, int bytes);

void CycleChatKana(struct ChatCanvas *canvas);
void ClearChatCanvas(struct ChatCanvas *canvas);
unsigned char *TrimChatLines(unsigned char *pixels, int *lines, int reserveName);

#endif
