#if defined(EXTEND_HOTPLUG) || defined(EXTEND_PASSME)
#include "boot_menu.h"

void SetMasterBrightness(volatile u16 *reg, int brightness);
#include "menu_cards.h"

void CancelMenuCardSelection(int slot)
{
    if (BootMenu.action == slot &&
        (BootMenu.state == SLIDE_SELECTION || BootMenu.state == FADE_TO_GAME)) {
        BootMenu.tiles[slot].config = MenuButtons[slot];
        BootMenu.action = -1;
        BootMenu.state = BROWSE_MENU;
        BootMenu.fade = 0;
        *(volatile u16 *)0x04001050 = 0;
        SetMasterBrightness((volatile u16 *)0x0400006c, 0);
        SetMasterBrightness((volatile u16 *)0x0400106c, 0);
    }
    /* A card change must not cancel another touch or dialog.
     * 拔卡只取消对应卡槽的触摸操作。 */
    if (BootMenu.buttons.touch.first == (slot == SLOT1 ? 1 : 3))
        ResetTouchButtons(&BootMenu.buttons.touch);
    if (BootMenu.focus.selected == slot)
        InitMenuFocus(&BootMenu);
}

void UpdateMenuCards(void)
{
#ifdef EXTEND_HOTPLUG
    PollMenuSlot1();
#endif
    PollMenuSlot2();
}
#endif
