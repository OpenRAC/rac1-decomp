/* The PAL v1.00 version. The shared one, in src/overlays/shared/cutscene_and_movie_playback.c, says what it does. */
void handle_pause_input(void) {
    int mode, level, no_pad, on_rail_ship;
    unsigned char *special_items;

    if (gDebugFreeCamLvl.step_delay) {
        if (--gDebugFreeCamLvl.step_delay == 0)
            gDebugFreeCamLvl.run_flags = DEBUG_RUN_STEPS;
    }
    if ((gDebugFreeCamLvl.run_flags & DEBUG_RUN_STEPS) && (g_controller_state.pressed & PAD_L3)) {
        g_controller_state.pressed = ~gDebugFreeCamLvl.step_held & g_controller_state.held;
        g_controller_state.released = ~g_controller_state.held & gDebugFreeCamLvl.step_held;
        gDebugFreeCamLvl.step_held = g_controller_state.held & ~PAD_L3;
    }

    mode = cinematic_mode;
    if (mode == GAME_MODE_PLAY && (mode_freeze_flags & CARD_FLAG_REMOVED) &&
        cinematic_mode_frames >= MODE_START_FRAMES) {
        ((void (*)(int, int))mode_freeze_init)(FREEZE_CARD, 0);
        return;
    }

    no_pad = g_controller_state.device_state == 0;
    if (level_menu_system_field_f0 && mode == GAME_MODE_PLAY) {
        PauseAllSounds(MENU_OPEN);
        return;
    }
    level = g_current_level_index;
    if (level == LEVEL_QUARTU && cinematic_mode_frames >= MODE_START_FRAMES &&
        g_hero.vehicle_mode == HERO_AS_GIANT_CLANK && ((g_controller_state.pressed & PAD_START) || no_pad) &&
        g_hero.state.current != HERO_STATE_STAND_STILL) {
        if (g_current_follow_cam->id == 19)
            return;
        ((void (*)(int, int))mode_freeze_init)(FREEZE_LEAVE_GIANT_CLANK, 0);
        return;
    }

    /* In a ship that flies by itself (assumed) there is no menu, only the question to stop. */
    on_rail_ship = 0;
    if (g_hero.state.control_mode == HERO_MODE_NO_CONTROL && g_hero.state.current == HERO_STATE_RIDE &&
        g_hero.ship_moby) {
        int oclass = ((Moby *)g_hero.ship_moby)->oclass;
        if (oclass == MOBY_CLASS_FIGHTER_JET_69 || oclass == MOBY_CLASS_FIGHTER_JET_1379 ||
            oclass == MOBY_CLASS_JET_FIGHTER)
            on_rail_ship = 1;
    }
    if (on_rail_ship && cinematic_mode_frames >= MODE_START_FRAMES &&
        ((g_controller_state.pressed & PAD_START) || no_pad) && g_hero.state.current != HERO_STATE_STAND_STILL &&
        g_current_follow_cam->id != 19) {
        ((void (*)(int, int))mode_freeze_init)(FREEZE_LEAVE_FLIGHT, 0);
        return;
    }
    if (mode == GAME_MODE_PLAY && (level == LEVEL_BATALIA || level == LEVEL_HOVEN) &&
        ((g_controller_state.pressed & PAD_START) || no_pad) && g_hero.state.current == HERO_STATE_RIDE) {
        ((void (*)(int, int))mode_freeze_init)(FREEZE_LEAVE_FLIGHT, 0);
        return;
    }
    if (((g_controller_state.pressed & PAD_START) || no_pad) && cinematic_mode_frames >= MODE_START_FRAMES &&
        g_hero.state.current != HERO_STATE_STAND_STILL && g_hero.state.control_mode == HERO_MODE_HOVERBOARD) {
        ((void (*)(int, int))mode_freeze_init)(FREEZE_RACE, 0);
        return;
    }
    if (((g_controller_state.pressed & PAD_START) || no_pad) && cinematic_mode_frames >= MODE_START_FRAMES &&
        g_hero.state.current != HERO_STATE_STAND_STILL && g_hero.items[0].switch_lock != 2 &&
        g_hero.state.current != HERO_STATE_RIDE && g_hero.state.current != HERO_STATE_VISIBOMB &&
        !g_hero.fall_fade_pending && g_hero.health.hp && mode == GAME_MODE_PLAY) {
        PauseAllSounds(MENU_OPEN);
        return;
    }
    if (!(gDebugFreeCamLvl.run_flags & DEBUG_RUN_STEPS) && cinematic_mode_frames >= MODE_START_FRAMES &&
        (g_controller_state.pressed & (PAD_SELECT | PAD_R3)) && g_hero.state.control_mode != HERO_MODE_HOVERBOARD &&
        g_hero.state.current != HERO_STATE_STAND_STILL && g_hero.state.current != HERO_STATE_RIDE &&
        g_hero.state.current != HERO_STATE_VISIBOMB && !g_hero.fall_fade_pending && g_hero.health.hp &&

        mode == GAME_MODE_PLAY && !on_rail_ship && !gDebugFreeCamLvl.step_delay) {
        PauseAllSounds(MENU_OPEN_MAP);
        return;
    }
    /* Tells once what the icon of the automatic save is. */
    /* KEPT: this version reads a word just after the state of the card here, not the one that the menu sets. */
    if (*(s32 *)(memory_card_state + 252) && !(special_items = (unsigned char *)gSpecialItems)[16] &&
        cinematic_mode_frames >= MODE_START_FRAMES && !challenge_mode_count && !g_hero.fall_fade_pending &&
        g_hero.health.hp && scale_ticks(30) < level_frame_counter && g_current_level_index) {
        ((void (*)(int, int))mode_freeze_init)(FREEZE_SAVE_ICON, 0);
        special_items[16] = 1;
        return;
    }
    if (g_hero.state.current != HERO_STATE_VISIBOMB && g_hero.state.current != HERO_STATE_RIDE)
        update_timed_hud_visibility();
    /* L3 shows the health and the bolts. */
    if ((g_controller_state.pressed & PAD_L3) && g_hero.state.current != HERO_STATE_VISIBOMB &&
        g_hero.state.current != HERO_STATE_RIDE) {
        int element;
        element = show_health_hud();
        hud_keep_visible(element, scale_ticks(180));
        element = show_hud_element(HUD_SLOT_BOLTS, HUD_ICON_BOLTS, (int)initialize_bolt_counter_hud,
                                   (int)update_bolt_counter_hud_animation_and_visibility,
                                   (int)draw_bolt_counter_hud_panel, (int)&gBolts, 9999999);
        hud_keep_visible(element, scale_ticks(180));
    }
    if (map_menu_state_field_24) {
        MoveUsage *usage = (MoveUsage *)usage_stats;
        COUNT_USE(usage[9]);
    }
    if (ship_level_exit_requested) {
        ship_level_exit_requested = 0;
        if (g_hero.health.hp) {
            prepare_level_transition_with_help_cleanup();
            return;
        }
    }
    if (RUNS(DEBUG_RUN_MOBYS))
        reset_frame_counters();
    if (RUNS(DEBUG_RUN_MOBYS)) {
        count_expired_mobys();
        update_visible_resident_objects();
        enqueue_voice_request();
        update_ambience_target_cycle();
    }
    Profile_Mark_a(level_profile_mark_after_mobys, 3);
    if (RUNS(DEBUG_RUN_HERO))
        coordinate_hero_frame_update();
    Profile_Mark_a(level_profile_mark_after_hero, 7);
    if (RUNS(DEBUG_RUN_PARTS)) {
        UpdateParts();
        update_glints();
    }
    Profile_Mark_a(level_profile_mark_after_parts, 5);
    if (RUNS(DEBUG_RUN_CAMERA)) {
        Camera_UpdateFrame();
    } else if (gDebugFreeCamLvl.control) {
        update_debug_camera();
        if (gDebugFreeCamLvl.control == DEBUG_CONTROL_CAMERA_WITH_HERO)
            update_hero_from_debug_camera();
    }
    Profile_Mark_a(level_profile_mark_after_camera, 8);
    sound_update();
    Profile_Mark_a(level_profile_mark_after_sound, 6);
    UpdateAllPointLights();
    update_resident_packed_direction();
    update_hud_elements(1);
    Help_Update();
    if (RUNS(DEBUG_RUN_MOBYS))
        update_game_frame_and_idle_counters();
    if (gDebugFreeCamLvl.profiler_mode == 2)
        Profile_Mark_b();
    if (gDebugFreeCamLvl.profiler_mode == 3)
        Profile_Mark_b();
    if (gDebugFreeCamLvl.profiler_mode == 4)
        Profile_Mark_b();
    if (gDebugFreeCamLvl.profiler_mode == 5)
        Profile_Mark_b();
    if (gDebugFreeCamLvl.profiler_mode == 6)
        Profile_Mark_b();
}
