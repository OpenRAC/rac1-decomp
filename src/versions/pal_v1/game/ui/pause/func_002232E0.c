extern short D_E1_0013E05A[];
/* The PAL v1.00 version. The shared one, in src/game/ui/pause.c, says what it does. */
int process_global_state_flags(void) {
    int pressed = g_controller_state.pressed;

    if (pressed & PAD_CIRCLE) {
        if (mode_freeze_state == CARD_MENU_READY || mode_freeze_state == CARD_MENU_HAS_SAVE) {
            menu_system.next = &restart_confirm_page;
        } else {
            load_level_zero_preserving_progress(-1);
            request_space_load(0);
            *(short *)D_E1_0013E05A = 1;
        }
        return 0;
    }
    if (pressed & PAD_CROSS) {
        /* What was found after the save stays found. */
        u8 gold_bolts[4];
        u8 skill_point;
        int i;

        {
            u8 *done = gSkillPoints;
            skill_point = done[29];
        }
        for (i = 0; i < 4; i++) {
            gold_bolts[i] = gold_bolts_collected_18[i];
        }
        {
            MenuSystem *menu = &menu_system;
            memcard_RestoreGame(menu->kept_save);
        }
        {
            u8 *done = gSkillPoints;
            done[29] = skill_point;
        }
        for (i = 0; i < 4; i++) {
            gold_bolts_collected_18[i] = gold_bolts[i];
        }
        challenge_mode = 1;
        memcard_Save(0, -1);
        clear_scene_state_buffers();
        FadeToBlack(scale_game_frame_count(16));
        g_hero.fall_fade_pending = 1;
        return -1;
    }
    return 0;
}
