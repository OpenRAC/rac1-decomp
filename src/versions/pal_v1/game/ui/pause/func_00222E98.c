extern int D_E1_001D5C94;
/* The PAL v1.00 version. The shared one, in src/game/ui/pause.c, says what it does. */
int update_menu_cycle_selection(MenuScreen *screen) {
    PadState *pad = &g_controller_state; /* KEPT: one in each block, as in update_menu_option_list. */
    int pressed;

    if (pad->pressed_unmasked & PAD_MENU_CLOSE) {
        if (D_E1_001D5C94 == 0) {
            return 1;
        }
    }
    {
        PadState *pad = &g_controller_state;
        if (pad->pressed_unmasked & PAD_TRIANGLE) {
            MenuSystem *menu = &menu_system;
            MenuPage *back = menu->current->back;
            if (back != 0) {
                menu->next = back;
            } else if (menu->close_locked == 0) {
                return -1;
            }
        }
    }
    {
        PadState *pad = &g_controller_state;
        pressed = pad->pressed;
    }
    if (pressed & (PAD_CROSS | PAD_RIGHT)) {
        screen->data.cycle.selection = (screen->data.cycle.selection + 1) % 12;
        Moby_PlaySound(1, 17, screen->moby);
    } else if (pressed & (PAD_CIRCLE | PAD_LEFT)) {
        screen->data.cycle.selection = (screen->data.cycle.selection + 11) % 12;
        Moby_PlaySound(1, 17, screen->moby);
    }
    return 0;
}
