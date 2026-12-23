/* The US and PAL v1.00 version. The shared one, in src/game/ui/menu.c, says what it does. */
void CardMenu_State04AdvanceOnStatus(void) {
    MemoryCardState *b = (MemoryCardState *)memory_card_state;
    int v;
    mode_freeze_flags &= ~CARD_FLAG_NO;
    v = b->card[0].result;
    if (v == 0) {
        mode_freeze_state = CARD_MENU_FORMATTED;
    } else if (v == -1) {
        b->card[0].result = 0;
        mode_freeze_state = CARD_MENU_FORMATTED;
    } else if (v == -2) {
        mode_freeze_state = CARD_MENU_UNFORMATTED;
    }
}
