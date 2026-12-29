#ifndef MESSAGE_BOX_H
#define MESSAGE_BOX_H

#include "linked_list.h"

struct TextContext;

struct MessageBox {
    struct ListNode links;
    short x, y;
    unsigned char width, height;
    int shape;
    unsigned short tile, palette, count;
    unsigned short message, entry;
    const void *layout;
    struct TextContext *context;
    unsigned char uploaded;
};

void RenderLayoutText(struct TextContext *context, struct MessageBox *box, const void *layout,
                      unsigned index, int id, const unsigned short *overrideText, int init, int color);
void InitMessageBox(void *context, struct MessageBox *box, const void *layout, int id);
void InitLayoutText(void *context, struct MessageBox *box, const void *layout, unsigned entry);
void DrawMessage(struct MessageBox *box, const void *layout, int id);
void DrawLayoutText(struct MessageBox *box, const void *layout, unsigned entry);
void DrawMessageText(struct MessageBox *box, const unsigned short *text);
void DrawMessageTextWithColor(struct MessageBox *box, const unsigned short *text, int color);

#endif
