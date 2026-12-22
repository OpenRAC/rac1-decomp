/* The US and PAL v1.00 version. The shared one, in src/game/ui/menu.c, says what it does. */
void save_card_state_init(void) {
    mode_freeze_state = CARD_MENU_START;
    memory_card_state_i[0x3D] = 0;
    memory_card_state_i[0x07] = memory_card_state_i[0x2F];
}
