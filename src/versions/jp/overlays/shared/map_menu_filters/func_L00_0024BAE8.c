/* The JP version. The shared one, in src/overlays/shared/map_menu_filters.c, says what it does. */
void MarkSelectedCardSlot(void) {
    MemoryCardState *card = &memory_card_state;

    if (card->state >= 3 || card->job >= 0) {
        int index = card->cur;
        char *requests = (char *)&card->card[0].request;
        int *request = (int *)(index * sizeof(McCard) + requests);
        if (*request == 1)
            *request = 2;
    }
    card = &memory_card_state;
    if (card->card[0].result < -1 || card->error) {
        mode_freeze_state = CARD_MENU_START;
        return;
    }
    if (card->card[0].x14 == -2) {
        if (card->card[0].free + card->card[0].used_blocks < 351) {
            mode_freeze_state = CARD_MENU_FULL;
            return;
        }
        mode_freeze_state = CARD_MENU_NO_SAVE;
        return;
    }
    if (card->card[0].x14 >= -1)
        mode_freeze_state = CARD_MENU_HAS_SAVE;
}
