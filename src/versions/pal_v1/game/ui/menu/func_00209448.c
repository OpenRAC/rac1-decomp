/* The PAL v1.00 version. The shared one, in src/game/ui/menu.c, says what it does. */
void save_card_state_formatting(void) {
    char *s = memory_card_state;
    if (*(int *)(s + 0xD4) == 2 && *(int *)(s + 0xDC) < 0) {
        if (*(int *)(s + 0xE4) != 0) {
            mode_freeze_state = CARD_MENU_FORMAT_FAILED;
            mode_freeze_flags |= CARD_FLAG_MESSAGE;
            return;
        }
        mode_freeze_state = CARD_MENU_START_CREATE;
    }
}
