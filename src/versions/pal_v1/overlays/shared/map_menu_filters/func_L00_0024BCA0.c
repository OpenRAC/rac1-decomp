/* The PAL v1.00 version. The shared one, in src/overlays/shared/map_menu_filters.c, says what it does. */
void CardMenu_AdvanceOrAlternate(void) {
    MenuState *p = &memory_card_state;
    if (p->v[53] == 2 && p->v[55] < 0) {
        if (p->v[57]) {
            mode_freeze_state = CARD_MENU_CREATE_FAILED;
            mode_freeze_flags_m |= CARD_FLAG_MESSAGE;
        } else {
            p->v[48] = 0;
            p->v[55] = 7;
            p->v[5] = 0;
            p->v[56] = 0;
            mode_freeze_state = CARD_MENU_HAS_SAVE;
        }
    }
}
