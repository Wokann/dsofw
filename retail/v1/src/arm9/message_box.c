#include "messages.h"
#include "message_box.h"

/* Without a message ID, use the supplied text or the layout string.
 * 无消息编号时使用传入的文本或布局自带的字符串。 */
enum { NO_MESSAGE = 0xffff };

void InitMessageBox(void *context, struct MessageBox *box, const void *layout, int id)
{
    RenderLayoutText(context, box, layout, GetMessageLayoutEntry(id), id, 0, 1, -1);
}

void InitLayoutText(void *context, struct MessageBox *box, const void *layout, unsigned entry)
{
    RenderLayoutText(context, box, layout, entry, NO_MESSAGE, 0, 1, -1);
}

void DrawMessage(struct MessageBox *box, const void *layout, int id)
{
    unsigned entry = GetMessageLayoutEntry(id);
    RenderLayoutText(box->context, box, layout, (unsigned short)entry, id, 0, 0, -1);
}

void DrawLayoutText(struct MessageBox *box, const void *layout, unsigned entry)
{
    RenderLayoutText(box->context, box, layout, entry, NO_MESSAGE, 0, 0, -1);
}

void DrawMessageText(struct MessageBox *box, const unsigned short *text)
{
    RenderLayoutText(box->context, box, box->layout, box->entry, NO_MESSAGE, text, 0, -1);
}

void DrawMessageTextWithColor(struct MessageBox *box, const unsigned short *text, int color)
{
    RenderLayoutText(box->context, box, box->layout, box->entry, NO_MESSAGE, text, 0, color);
}
