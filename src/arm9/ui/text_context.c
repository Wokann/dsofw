#include "nitro/mi.h"
#include "types.h"
#include "system_language.h"
#include "messages.h"

struct {
    struct TextContext main, sub;
    u8 mainTiles[65536], subTiles[65536];
} TextContexts;

struct TextContext *ResetMainTextContext(void)
{
    TextContexts.main.isMain = 1;
    TextContexts.main.tiles = TextContexts.mainTiles;
    return &TextContexts.main;
}

struct TextContext *ResetSubTextContext(void)
{
    TextContexts.sub.isMain = 0;
    TextContexts.sub.tiles = TextContexts.subTiles;
    return &TextContexts.sub;
}

void InitTextContext(struct TextContext *context, u32 tileBytes)
{
    volatile u32 zero;
    InitLinkedList(&context->list, 0);
    SetMessageLanguage(SYSTEM_LANGUAGE);
    /* OBJ tile indices advance in units of 128 bytes. / OBJ 图块编号以 128 字节为单位。 */
    context->first = tileBytes >> 7;
    context->next = tileBytes >> 7;
    zero = 0;
    MIi_CpuClearFast(zero, context->tiles, 65536);
}
