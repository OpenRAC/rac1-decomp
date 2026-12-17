extern void mode_freeze_init(int, int);
/* Only in PAL v1.00, with the code of src/game/ui/menu.c. */
void func_E1_002089F8(void) {
    MemoryCardState *b = (MemoryCardState *)memory_card_state;

    if (b->state < 3 && b->err < 0) {
        if (b->err_latch != 0) {
            mode_freeze_init(FREEZE_CARD, 0);
            mode_freeze_state = CARD_MENU_SAVE_FAILED;
            mode_freeze_flags |= CARD_FLAG_MESSAGE;
        } else {
            mode_freeze_state = CARD_MENU_READY;
        }
    }
}
