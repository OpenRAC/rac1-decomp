/* The PAL v1.00 version. The shared one, in src/overlays/shared/map_menu_filters.c, says what it does. */
void AdvanceCardMenu(void) {
    int old = mode_freeze_flags;
    int not_load = old & ~CARD_FLAG_LOAD;
    int flags = not_load & ~CARD_FLAG_SAVE;

    mode_freeze_flags = flags;
    if (memory_card_state.save_requests == 0)
        mode_freeze_state = CARD_MENU_START;
    else if (old & CARD_FLAG_SAVE_FAILED) {
        mode_freeze_state = CARD_MENU_SAVE_FAILED;
        mode_freeze_flags = (flags ^ CARD_FLAG_SAVE_FAILED) | CARD_FLAG_MESSAGE;
    } else if (old & CARD_FLAG_LOAD_FAILED) {
        mode_freeze_state = CARD_MENU_LOAD_FAILED;
        mode_freeze_flags = (flags ^ CARD_FLAG_LOAD_FAILED) | CARD_FLAG_MESSAGE;
    } else if (memory_card_state.card[0].result != 0) {
        memory_card_state.save_requests = 0;
        mode_freeze_flags = flags | CARD_FLAG_REMOVED;
        mode_freeze_state = CARD_MENU_REMOVED;
    } else if (old & CARD_FLAG_AUTO_SAVE) {
        mode_freeze_flags = flags ^ CARD_FLAG_AUTO_SAVE;
        mode_freeze_state = CARD_MENU_AUTO_SAVING;
    }
}
