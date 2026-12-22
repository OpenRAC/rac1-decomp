/* The JP version. The shared one, in src/game/ui/pause.c, says what it does. */
int update_level_selection_map_screen(void) {
    if (g_controller_state.pressed_unmasked & (PAD_CROSS | PAD_CIRCLE)) {
        menu_system_next_page = planet_list_page;
    }
    return 0;
}
