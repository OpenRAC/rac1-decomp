/* The PAL v1.00 version. The shared one, in src/game/ui/menu.c, says what it does. */
void save_card_state_creating_save(void) {
    char *s = memory_card_state;
    if (*(int *)(s + 0xD4) == 2 && *(int *)(s + 0xDC) < 0) {
        if (*(int *)(s + 0xE4) != 0) {
            mode_freeze_state = CARD_MENU_CREATE_FAILED;
            mode_freeze_flags |= CARD_FLAG_MESSAGE;
            return;
        }
        *(int *)(s + 0xDC) = 7;
        *(int *)(s + 0xC0) = 0;
        *(int *)(s + 0x14) = 0;
        *(int *)(s + 0xE0) = 0;
        mode_freeze_state = CARD_MENU_HAS_SAVE;
    }
}
