/* The JP version. The shared one, in src/overlays/shared/pause_menu.c, says what it does. */
int Menu_GoNextWithFlag(void) {
    int pressed = g_controller_state.pressed;
    if (pressed & (PAD_CIRCLE | PAD_CROSS)) {
        MenuSystem *menu = &level_menu_system;
        MenuPage *page;
        menu->question = 0;
        page = menu->current;
        menu->next = page->back;
        page->confirmed = 1;
    } else if (pressed & PAD_TRIANGLE) {
        MenuSystem *menu = &level_menu_system;
        MenuPage *page = menu->current;
        menu->next = page->back;
        page->confirmed = 0;
    }
    return 0;
}
