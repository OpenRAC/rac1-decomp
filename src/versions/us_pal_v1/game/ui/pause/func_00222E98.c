/* MenuSystem.close_locked, at its address in each of the two versions */
#if defined(VERSION_US)
extern int menu_close_locked __asm__("D_U_001D5D14");
#else
extern int menu_close_locked __asm__("D_E1_001D5C94");
#endif
/* The US and PAL v1.00 version. The shared one, in src/game/ui/pause.c, says what it does. */
int update_menu_cycle_selection(MenuScreen *screen) {
    PadState *pad = &g_controller_state; /* KEPT: one in each block, as in update_menu_option_list. */
    int pressed;

    if (pad->pressed_unmasked & PAD_MENU_CLOSE) {
        if (menu_close_locked == 0) {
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
        screen->data.cycle.selection = (screen->data.cycle.selection + 1) % CYCLE_PICTURES;
        Moby_PlaySound(MENU_SOUND_MOVE, MENU_SOUND_FLAGS, screen->moby);
    } else if (pressed & (PAD_CIRCLE | PAD_LEFT)) {
        screen->data.cycle.selection = (screen->data.cycle.selection + CYCLE_PICTURES - 1) % CYCLE_PICTURES;
        Moby_PlaySound(MENU_SOUND_MOVE, MENU_SOUND_FLAGS, screen->moby);
    }
    return 0;
}
