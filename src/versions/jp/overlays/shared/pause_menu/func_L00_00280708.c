extern MenuSystem D_J_001B9E70;
/* The JP version. The shared one, in src/overlays/shared/pause_menu.c, says what it does. */
int Menu_GoBackWithFlag(void) {
    int state = mode_freeze_state;
    unsigned int pressed;

    if (state != CARD_MENU_HAS_SAVE && state != CARD_MENU_READY) {
        D_J_001B9E70.next = D_J_001B9E70.current->back;
        return 0;
    }
    pressed = (unsigned int)g_controller_state.pressed;
    if (pressed & (PAD_CIRCLE | PAD_CROSS)) {
        D_J_001B9E70.question = 0;
        D_J_001B9E70.next = D_J_001B9E70.current->back;
        D_J_001B9E70.current->confirmed = 1;
    } else if (pressed & PAD_TRIANGLE) {
        D_J_001B9E70.next = D_J_001B9E70.current->back;
        D_J_001B9E70.current->confirmed = 0;
    }
    return 0;
}
