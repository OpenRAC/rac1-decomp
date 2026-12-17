/* The JP version. The shared one, in src/overlays/shared/pause_menu.c, says what it does. */
int pause_menu_entry_input(MenuScreen *screen) {
    unsigned int pressed = g_controller_state.pressed_unmasked;
    if (pressed & PAD_MENU_CLOSE) {
        if (screen->data.list.flags & LIST_CHOOSES_PLANET)
            map_menu_state_target_level = g_current_level_index;
        return -1;
    }
    if (pressed & PAD_TRIANGLE) {
        MenuPage *back;
        if (screen->data.list.flags & LIST_CHOOSES_PLANET)
            map_menu_state_target_level = g_current_level_index;
        back = level_menu_system.current->back;
        if (back) {
            level_menu_system.next = back;
            return 0;
        }
        if (!level_menu_system.close_locked)
            return -1;
    }
    if (g_controller_state.pressed_unmasked & (PAD_CIRCLE | PAD_CROSS)) {
        memory_card_state_field_fc = 0;
        memcard_last_save_slot = -1;
        level_loop_exit_requested = 1;
        skip_frame = 1;
    }
    return 0;
}
