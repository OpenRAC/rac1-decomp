/* The PAL v1.00 version. The shared one, in src/game/ui/menu.c, says what it does. */
void save_card_state_good_save(void) {
    int flags = mode_freeze_flags;
    char *b;
    int nf;
    mode_freeze_flags = flags & ~CARD_FLAG_LOAD;
    b = memory_card_state;
    nf = mode_freeze_flags & ~CARD_FLAG_SAVE;
    mode_freeze_flags = nf;
    if (*(int *)(b + 0xF4) == 0) {
        mode_freeze_state = CARD_MENU_START;
        return;
    }
    if (flags & CARD_FLAG_SAVE_FAILED) {
        mode_freeze_state = CARD_MENU_SAVE_FAILED;
        mode_freeze_flags = (nf ^ CARD_FLAG_SAVE_FAILED) | CARD_FLAG_MESSAGE;
        return;
    }
    if (flags & CARD_FLAG_LOAD_FAILED) {
        mode_freeze_state = CARD_MENU_LOAD_FAILED;
        mode_freeze_flags = (nf ^ CARD_FLAG_LOAD_FAILED) | CARD_FLAG_MESSAGE;
        return;
    }
    if (*(int *)(b + 0x1C) != 0) {
        *(int *)(b + 0xF4) = 0;
        mode_freeze_flags = nf | CARD_FLAG_REMOVED;
        mode_freeze_state = CARD_MENU_REMOVED;
        return;
    }
    if (flags & CARD_FLAG_AUTO_SAVE) {
        mode_freeze_flags = nf ^ CARD_FLAG_AUTO_SAVE;
        mode_freeze_state = CARD_MENU_AUTO_SAVING;
    }
}
