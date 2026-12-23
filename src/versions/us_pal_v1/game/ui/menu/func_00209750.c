/* The US and PAL v1.00 version. The shared one, in src/game/ui/menu.c, says what it does. */
void CardMenu_State16NextState(void) {
    int old;
    int flags;
    MemoryCardState *b;
    old = mode_freeze_flags;
    mode_freeze_flags = old & ~CARD_FLAG_LOAD;
    flags = mode_freeze_flags & ~CARD_FLAG_SAVE;
    mode_freeze_flags = flags;
    if (old & CARD_FLAG_SAVE_FAILED) {
        mode_freeze_state = CARD_MENU_SAVE_FAILED;
        mode_freeze_flags = (flags ^ CARD_FLAG_SAVE_FAILED) | CARD_FLAG_MESSAGE;
        return;
    }
    if (old & CARD_FLAG_LOAD_FAILED) {
        mode_freeze_state = CARD_MENU_LOAD_FAILED;
        mode_freeze_flags = (flags ^ CARD_FLAG_LOAD_FAILED) | CARD_FLAG_MESSAGE;
        return;
    }
    b = (MemoryCardState *)memory_card_state;
    if (b->card[0].result != 0) {
        mode_freeze_state = CARD_MENU_START;
        return;
    }
    if (*(int *)((char *)b + 0xF4) != 0) {
        mode_freeze_state = CARD_MENU_READY;
    }
}
