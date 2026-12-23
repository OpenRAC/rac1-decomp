/* Only in the US and PAL v1.00 versions, with the code of src/game/ui/menu.c. */
void func_E1_00208478(void) {
    MemoryCardState *b = (MemoryCardState *)memory_card_state;

    b->job = -1;
    b->job_card = -1;
    mode_freeze_state = CARD_MENU_CHECK_CARD;
}
