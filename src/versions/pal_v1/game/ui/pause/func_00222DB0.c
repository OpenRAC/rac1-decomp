extern int D_E1_001D5C94;
/* The PAL v1.00 version. The shared one, in src/game/ui/pause.c, says what it does. */
int handle_cyclic_menu_selection_input(MenuScreen *screen) {
    PadState *pad = &g_controller_state; /* KEPT: one in each block, as in update_menu_option_list. */
    int pressed, before;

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
    before = screen->data.list.selected;
    if (pressed & PAD_CROSS) {
        screen->data.list.selected = (before + 1) % 30;
    } else if (pressed & PAD_CIRCLE) {
        screen->data.list.selected = (before + 29) % 30;
    }
    if (screen->data.list.selected != before) {
        Moby_PlaySound(1, 17, screen->moby);
    }
    return 0;
}
