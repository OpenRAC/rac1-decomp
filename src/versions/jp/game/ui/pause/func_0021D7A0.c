/* The JP version. The shared one, in src/game/ui/pause.c, says what it does. */
int update_menu_item_slots(MenuScreen *screen) {
    MenuScreen *grid = current_menu_page->focus;
    int item = grid->data.grid.cells[grid->data.grid.selected_cell].id;
    int old = screen->data.slots.cursor;
    PadState *pad = &g_controller_state;
    int i;

    if (pad->pressed_unmasked & PAD_R1) {
        screen->data.slots.cursor = (old + 1) % 8;
    }
    if (pad->pressed_unmasked & PAD_L1) {
        screen->data.slots.cursor = (screen->data.slots.cursor + 7) % 8;
    }
    if (screen->data.slots.cursor != old) {
        Moby_PlaySound(1, 17, screen->moby);
    }
    if (item != 0 && item_available[item] != 0 && (pad->pressed_unmasked & (PAD_CROSS | PAD_CIRCLE))) {
        /* KEPT: the whole table; with a pointer to the row the code is different. */
        MoveUsage *usage = usage_stats;

        /* COUNT_USE, but with scale_game_frame_count. */
        if (usage[USAGE_QUICK_SELECT_SET].count < 0xFFFF) {
            usage[USAGE_QUICK_SELECT_SET].count++;
        }
        if (scale_game_frame_count(gameplay_event_frame_count) / 600 > usage[USAGE_QUICK_SELECT_SET].last_time) {
            usage[USAGE_QUICK_SELECT_SET].last_time = scale_game_frame_count(gameplay_event_frame_count) / 600;
        }
        usage[USAGE_QUICK_SELECT_SET].level_mask =
            usage[USAGE_QUICK_SELECT_SET].level_mask | (1 << g_current_level_index) | 0x80000000;
        for (i = 0; i < 8; i++) {
            if (screen->data.slots.items[i] == item) {
                break;
            }
        }
        if (i < 8) {
            screen->data.slots.items[i] = 0;
        }
        screen->data.slots.items[screen->data.slots.cursor] = item;
        screen->data.slots.cursor = (screen->data.slots.cursor + 1) % 8;
    }
    return 0;
}
