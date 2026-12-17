/* The PAL v1.00 version. The shared one, in src/game/ui/menu.c, says what it does. */
void save_card_state_format_pending(void) {
    char *s = memory_card_state;
    *(int *)(s + 0x1C) = 0;
    if (*(int *)(s + 0xDC) < 0) {
        *(int *)(s + 0xE0) = 0;
        *(int *)(s + 0xDC) = 3;
    }
    mode_freeze_state = CARD_MENU_FORMATTING;
}
