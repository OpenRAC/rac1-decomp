/* MenuSystem.close_locked, at its address in each of the two versions */
#if defined(VERSION_US)
extern int menu_close_locked __asm__("D_U_001D5D14");
#else
extern int menu_close_locked __asm__("D_E1_001D5C94");
#endif
/* The US and PAL v1.00 version. The shared one, in src/game/ui/pause.c, says what it does. */
s32 sound_options_menu(MenuScreen *menu) {
    s32 previous_selection;
    s32 *sound_volume_ptr;
    s32 previous_music_volume;
    s32 previous_sound_volume;
    s32 scaled_sound_volume;

    if ((g_controller_state.pressed_unmasked & PAD_MENU_CLOSE) && (menu_close_locked == 0)) {
        return 1;
    }
    if (g_controller_state.pressed_unmasked & PAD_TRIANGLE) {
        MenuPage *back_page = menu_system.current->back;

        if (back_page != 0) {
            menu_system.next = back_page;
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
        Moby_PlaySound(MENU_SOUND_MOVE, MENU_SOUND_FLAGS, menu->moby);
        if (menu->data.list.flags & LIST_CHOOSES_PLANET) {
            selected_level_index = menu_level_indices[menu->data.list.selected];
        }
    }
    previous_music_volume = music_volume;
    previous_sound_volume = sound_volume;
    sound_volume_ptr = &sound_volume;
    if (g_controller_state.held_unmasked & PAD_RIGHT) {
        if (menu->data.list.selected == 0) {
            sound_volume = (previous_sound_volume + VOLUME_STEP < VOICE_MAX_VOLUME + 1)
                               ? previous_sound_volume + VOLUME_STEP
                               : VOICE_MAX_VOLUME;
        }
        if (menu->data.list.selected == 1) {
            music_volume = (previous_music_volume + VOLUME_STEP < VOICE_MAX_VOLUME + 1)
                               ? previous_music_volume + VOLUME_STEP
                               : VOICE_MAX_VOLUME;
        }
    }
    if (g_controller_state.held_unmasked & PAD_LEFT) {
        if (menu->data.list.selected == 0) {
            sound_volume = (sound_volume - VOLUME_STEP <= 0) ? 0 : sound_volume - VOLUME_STEP;
        }
        if (menu->data.list.selected == 1) {
            music_volume = (music_volume - VOLUME_STEP <= 0) ? 0 : music_volume - VOLUME_STEP;
        }
    }
    if ((previous_music_volume != music_volume) || (previous_sound_volume != *sound_volume_ptr)) {
        voice_pool.group_volume[VOLUME_SOUNDS] = *sound_volume_ptr * 8 / 10;
        voice_pool.group_volume[VOLUME_SPEECH] = voice_pool.group_volume[VOLUME_MUSIC] = music_volume;
        voice_pool.group_volume[VOLUME_GROUP_3] = *sound_volume_ptr * 7 / 10;
        scaled_sound_volume = *sound_volume_ptr * 7 / 10;
        voice_pool.group_volume[VOLUME_GROUP_4] = scaled_sound_volume;
        voice_pool.group_volume[VOLUME_GROUP_5] = *sound_volume_ptr;
    }
    if (g_controller_state.pressed_unmasked & PAD_CROSS) {
        if (menu->data.list.selected == 2) {
            playback_mode = !playback_mode;
        }
        snd_SetPlaybackMode(!playback_mode);
        Moby_PlaySound(MENU_SOUND_CHOOSE, MENU_SOUND_FLAGS, menu->moby);
    }
    return 0;
}
