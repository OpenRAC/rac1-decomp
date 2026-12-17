/* The JP version. The shared one, in src/game/ui/pause.c, says what it does. */
int update_level_selection_map_screen(void) {
    if (g_controller_state.pressed_unmasked & (PAD_CROSS | PAD_CIRCLE)) {
        pause_current_action_list = pause_default_action_list;
    }
    return 0;
}
