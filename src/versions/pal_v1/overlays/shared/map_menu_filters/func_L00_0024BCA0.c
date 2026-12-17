/* The PAL v1.00 version. The shared one, in src/overlays/shared/map_menu_filters.c, says what it does. */
void CardMenu_AdvanceOrAlternate(void) {
    MemoryCardState *card = &memory_card_state;

    if (card->state == 2 && card->job < 0) {
        if (card->error) {
            mode_freeze_state = CARD_MENU_CREATE_FAILED;
            mode_freeze_flags |= CARD_FLAG_MESSAGE;
        } else {
            card->xC8 = 0;
            card->job = CARD_DO_LOOK_FOR_SAVES;
            card->card[0].x14 = 0;
            card->job_card = 0;
            mode_freeze_state = CARD_MENU_HAS_SAVE;
        }
    }
}
