#include "versions/pal_v1.h"
/* CardMenu_State03ClearSlots as the US and PAL v1.00 versions have it. */
void CardMenu_State03ClearSlots_v1(void) {
    MemoryCardState *b = (MemoryCardState *)memory_card_state;

    b->job = -1;
    b->job_card = -1;
    mode_freeze_state = CARD_MENU_CHECK_CARD;
}
