/* Only in PAL v1.00, with the code of src/game/ui/menu.c. */
void func_E1_00208478(void) {
    MemoryCardState *b = (MemoryCardState *)memory_card_state;

    b->state = -1;
    b->sub = -1;
    mode_freeze_state = CARD_MENU_CHECK_CARD;
}
