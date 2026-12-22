/* The PAL v1.00 version. The shared one, in src/game/ui/menu.c, says what it does. */
void CardMenu_State11MarkSlotChoose(void) {
    MemoryCardState *b = (MemoryCardState *)memory_card_state;
    int v;
    if (b->card[0].result < -1) {
        mode_freeze_state = CARD_MENU_START;
        return;
    }
    v = b->card[0].save_index;
    if (v == -2) {
        if (b->card[0].free < 350) {
            mode_freeze_state = CARD_MENU_FULL;
        } else {
            mode_freeze_state = CARD_MENU_NO_SAVE;
        }
        return;
    }
    if (v >= -1) {
        mode_freeze_state = CARD_MENU_HAS_SAVE;
    }
}
