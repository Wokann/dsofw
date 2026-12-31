#ifndef MENU_CARDS_H
#define MENU_CARDS_H

/* Only a match in the current frame permits launch. A busy bus preserves a miss.
 * 只有本帧确认的卡才能启动，总线忙时保留此前的失配记录。 */
enum MenuCardStatus { CARD_UNCHECKED, CARD_CONFIRMED, CARD_SUSPECT };

struct MenuCardState {
    enum MenuCardStatus status;
    unsigned generation;
    unsigned selected;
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

static inline void RetireMenuCard(struct MenuCardState *card)
{
    card->status = CARD_UNCHECKED;
    ++card->generation;
}

static inline int SelectMenuCard(struct MenuCardState *card)
{
    if (card->status != CARD_CONFIRMED)
        return 0;
    card->selected = card->generation;
    return 1;
}

int SelectSlot1Game(void);
int SelectSlot2Game(void);
int ConfirmSlot1Launch(void);
int ConfirmSlot2Launch(void);
extern int MenuCardsActive;
void BeginMenuCards(void);
void RecheckMenuSlot1(void);
void RecheckMenuSlot2(void);
void BeginBackgroundCards(void);
void PollBackgroundSlot1(void);
void PollBackgroundSlot2(void);
void PollMenuSlot1(void);
void PollMenuSlot2(void);
void CancelMenuCardSelection(int slot);

#endif
