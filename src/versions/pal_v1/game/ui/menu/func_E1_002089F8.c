#include "versions/pal_v1.h"
extern void mode_freeze_init(int, int);
/* card_menu_auto_saving as the US and PAL v1.00 versions have it. */
void card_menu_auto_saving_v1(void) {
    MemoryCardState *b = (MemoryCardState *)memory_card_state;

    if (b->state < 3 && b->job < 0) {
        if (b->error != 0) {
            mode_freeze_init(FREEZE_CARD, 0);
            mode_freeze_state = CARD_MENU_SAVE_FAILED;
            mode_freeze_flags |= CARD_FLAG_MESSAGE;
        } else {
            mode_freeze_state = CARD_MENU_READY;
        }
    }
}
