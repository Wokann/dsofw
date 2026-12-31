#ifndef MENU_CARDS_H
#define MENU_CARDS_H

/* Only a match in the current frame permits launch. A busy bus preserves a miss.
 * 只有本帧确认的卡才能启动，总线忙时保留此前的失配记录。 */
enum MenuCardStatus { CARD_UNCHECKED, CARD_CONFIRMED, CARD_SUSPECT };

struct MenuCardState {
    enum MenuCardStatus status;
};

static inline void BeginCardSample(struct MenuCardState *card)
{
    if (card->status == CARD_CONFIRMED)
        card->status = CARD_UNCHECKED;
}

static inline int CardMissingTwice(struct MenuCardState *card)
{
    int removed = card->status == CARD_SUSPECT;
    card->status = CARD_SUSPECT;
    return removed;
}

void PollMenuSlot2(void);
void CancelMenuCardSelection(int slot);

#endif
