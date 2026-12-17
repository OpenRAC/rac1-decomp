/* The PAL v1.00 version. The shared one, in src/overlays/shared/pause_menu.c, says what it does. */
int Menu_CheckPageInput(MenuScreen *screen) {
    if (level_menu_system.current->focus != screen) {
        return 0;
    }
    if ((g_controller_state.pressed_unmasked & PAD_MENU_CLOSE) && level_menu_system.close_locked == 0) {
        return 1;
    }
    if (g_controller_state.pressed_unmasked & PAD_TRIANGLE) {
        MenuPage *back = level_menu_system.current->back;
        if (back != 0) {
            level_menu_system.next = back;
        } else if (level_menu_system.close_locked == 0) {
            return -1;
        }
    }
    return 0;
}
