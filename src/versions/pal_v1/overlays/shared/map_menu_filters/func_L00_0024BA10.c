/* The PAL v1.00 version. The shared one, in src/overlays/shared/map_menu_filters.c, says what it does. */
void SetMenuStateFromCardStatus(void) {
    char *b = (char *)&memory_card_state;
    if (*(int *)(b + 0xD4) == 2 && *(int *)(b + 0xDC) < 0) {
        if (*(int *)(b + 0xE4) != 0) {
            mode_freeze_state = CARD_MENU_FORMAT_FAILED;
            mode_freeze_flags |= CARD_FLAG_MESSAGE;
        } else {
            mode_freeze_state = CARD_MENU_START_CREATE;
        }
    }
}
