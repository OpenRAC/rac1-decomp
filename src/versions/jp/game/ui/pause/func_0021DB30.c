/* The JP version. The shared one, in src/game/ui/pause.c, says what it does. */
s32 sound_options_menu(MenuScreen *menu) {
    s32 previous_selection;
    s32 *sound_volume_ptr;
    s32 previous_music_volume;
    s32 previous_sound_volume;
    s32 scaled_sound_volume;

    if ((g_controller_state.pressed_unmasked & PAD_MENU_CLOSE) && (menu_system_close_locked == 0)) {
        return 1;
    }
    if (g_controller_state.pressed_unmasked & PAD_TRIANGLE) {
        MenuPage *back_page = menu_system.current->back;

        if (back_page != 0) {
            menu_system.next = back_page;
            return 0;
        } else if (menu_system.close_locked == 0) {
            return -1;
        }
    }
    previous_selection = menu->data.list.selected;
    if (g_controller_state.pressed_unmasked & PAD_UP) {
        menu->data.list.selected = (previous_selection + 2) % 3;
    }
    if (g_controller_state.pressed_unmasked & PAD_DOWN) {
        menu->data.list.selected = (menu->data.list.selected + 1) % 3;
    }
    if ((menu->data.list.selected != previous_selection) || (menu_system.current->pending_focus != 0)) {
        Moby_PlaySound(1, 17, menu->moby);
        if (menu->data.list.flags & LIST_CHOOSES_PLANET) {
            selected_level_index = menu_level_indices[menu->data.list.selected];
        }
    }
    previous_music_volume = music_volume;
    previous_sound_volume = sound_volume;
    sound_volume_ptr = &sound_volume;
    if (g_controller_state.held_unmasked & PAD_RIGHT) {
        if (menu->data.list.selected == 0) {
            sound_volume = (previous_sound_volume + 3 < 1025) ? previous_sound_volume + 3 : 1024;
        }
        if (menu->data.list.selected == 1) {
            music_volume = (previous_music_volume + 3 < 1025) ? previous_music_volume + 3 : 1024;
        }
    }
    if (g_controller_state.held_unmasked & PAD_LEFT) {
        if (menu->data.list.selected == 0) {
            sound_volume = (sound_volume - 3 <= 0) ? 0 : sound_volume - 3;
        }
        if (menu->data.list.selected == 1) {
            music_volume = (music_volume - 3 <= 0) ? 0 : music_volume - 3;
        }
    }
    if ((previous_music_volume != music_volume) || (previous_sound_volume != *sound_volume_ptr)) {
        voice_pool.group_volume[0] = *sound_volume_ptr * 8 / 10;
        voice_pool.group_volume[2] = voice_pool.group_volume[1] = music_volume;
        voice_pool.group_volume[3] = *sound_volume_ptr * 7 / 10;
        scaled_sound_volume = *sound_volume_ptr * 7 / 10;
        voice_pool.group_volume[4] = scaled_sound_volume;
        voice_pool.group_volume[5] = *sound_volume_ptr;
    }
    if (g_controller_state.pressed_unmasked & (PAD_CROSS | PAD_CIRCLE)) {
        if (menu->data.list.selected == 2) {
            playback_mode = !playback_mode;
        }
        snd_SetPlaybackMode(!playback_mode);
        Moby_PlaySound(0, 17, menu->moby);
    }
    return 0;
}
