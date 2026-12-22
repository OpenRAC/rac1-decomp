/* The JP version. The shared one, in src/game/system/space.c, says what it does. */
void DoSpaceTransition(void) {
    int language;
    int is_finished;
    int is_loaded;

    language = 5;
    coll_output.flags |= 0x80000000;
    g_game_mode = GAME_MODE_SPACE;
    level_render_state.ship_model = 0;
    if (level_available_b[LEVEL_BATALIA] != 0 || space_load_level >= LEVEL_BATALIA) {
        level_render_state.ship_model = 1;
    }
    if (level_available_b[LEVEL_OLTANIS] != 0 || space_load_level >= LEVEL_OLTANIS) {
        level_render_state.ship_model = 2;
    }
    flush_cache(0);
    snd_set_reverb_ex(2, 0, 0, 0, 0);
    snd_release_command_batches();
    snd_FlushSoundCommands();
    sound_StopAllSounds();
    music_Stop();
    cd_read_state_b.updates_suspended = 1;
    if (level_sound_defs != 0) {
        snd_UnloadBank(*(int *)(level_sound_defs + 28));
        snd_ResolveBankXREFS();
        STUB_printf(unloaded_sound_bank_format, *(int *)(level_sound_defs + 28));
    }
    sound_bank_handle_m = 0;
    snd_StreamSafeCdCallback(0);
    snd_StreamSafeCdSync(0);
    view_context_b.fog_color[2] = 16;
    view_context_b.fog_far = 524288.0f;
    view_context_b.fog_near_intensity = 255.0f;
    view_context_b.fog_color[0] = 0;
    view_context_b.fog_color[1] = 0;
    *(s32 *)&view_context_b.fog_near = 0;
    view_context_b.fog_far_intensity = 128.0f;
    SetBackgroundColor(0, 0, 0);
    if (space_load_level < 0) {
        while (memory_card_state_b.state >= 3 || memory_card_state_b.job >= 0) {
            memcard_update_state();
            Menu_RunStateHandler();
        }
        FadeToBlack(scale_game_frame_count(6));
        g_current_level_index_m = space_load_level;
        load_level_chunk_from_disc();
        sce_cd_sync(0);
        cd_read_state_b.updates_suspended = 0;
        DMAC_VIF1_Disable();
        return;
    }
    if (space_load_level == LEVEL_VELDIN1 && level_visit_state[LEVEL_VELDIN1] == 0) {
        FadeToBlack(scale_game_frame_count(6));
        show_story_slides(language, 0, 1, scale_game_frame_count(240), 0);
        play_level_transition_movie(0);
        show_story_slides(language, 2, 2, scale_game_frame_count(180), 0);
        play_level_transition_movie(1);
        g_current_level_index_m = space_load_level;
        show_story_slides(language, 3, 4, scale_game_frame_count(240), 1);
        play_level_transition_movie(2);
    } else if (g_current_level_index_m == LEVEL_VELDIN1 && space_load_level == LEVEL_NOVALIS &&
               level_visit_state[LEVEL_NOVALIS] == 0) {
        FadeToBlack(scale_game_frame_count(6));
        show_story_slides(language, 5, 6, scale_game_frame_count(240), 0);
        play_level_transition_movie(3);
        play_level_transition_movie(4);
        show_story_slides(language, 7, 7, scale_game_frame_count(180), 0);
        play_level_transition_movie(5);
        level_visit_state[g_current_level_index_m] = LEVEL_FINISHED;
        g_current_level_index_m = space_load_level;
        show_story_slides(language, 8, 8, scale_game_frame_count(240), 1);
    } else {
        if (space_load_level == LEVEL_EUDORA && level_visit_state[LEVEL_EUDORA] == 0) {
            FadeToBlack(scale_game_frame_count(12));
            show_story_slides(language, 9, 10, scale_game_frame_count(240), 0);
            play_level_transition_movie(6);
        }
        if (g_current_level_index_m == LEVEL_UMBRIS && level_visit_state[LEVEL_UMBRIS] != LEVEL_FINISHED &&
            level_available_b[LEVEL_BATALIA] != 0) {
            FadeToBlack(scale_game_frame_count(12));
            show_story_slides(language, 11, 11, scale_game_frame_count(240), 0);
            play_level_transition_movie(7);
        }
        if (space_load_level == LEVEL_GEMLIK && level_visit_state[LEVEL_GEMLIK] == 0) {
            FadeToBlack(scale_game_frame_count(12));
            show_story_slides(language, 12, 13, scale_game_frame_count(240), 0);
            play_level_transition_movie(8);
        }
        if (g_current_level_index_m == LEVEL_OLTANIS && level_visit_state[LEVEL_OLTANIS] != LEVEL_FINISHED &&
            level_available_b[LEVEL_QUARTU] != 0) {
            FadeToBlack(scale_game_frame_count(12));
            show_story_slides(language, 14, 14, scale_game_frame_count(240), 0);
            play_level_transition_movie(9);
        }
        if (space_load_level == LEVEL_KALEBO3 && level_visit_state[LEVEL_KALEBO3] == 0) {
            FadeToBlack(scale_game_frame_count(12));
            show_story_slides(language, 15, 16, scale_game_frame_count(240), 0);
            play_level_transition_movie(10);
        }
        if ((unsigned int)g_current_level_index_m < LEVEL_COUNT) {
            is_finished = 1;
            if (g_current_level_index_m == LEVEL_UMBRIS && level_available_b[LEVEL_BATALIA] == 0) {
                is_finished = 0;
            }
            if (g_current_level_index_m == LEVEL_OLTANIS && level_available_b[LEVEL_QUARTU] == 0) {
                is_finished = 0;
            }
            if (is_finished) {
                level_visit_state[g_current_level_index_m] = LEVEL_FINISHED;
            }
        }
        *(short *)&level_archive_load_busy_i = 1;
        is_loaded = 0;
        g_current_level_index_m = space_load_level;
        level_archive_load_stage_gp = 0;
        initialize_level_runtime();
        load_level_archive_table(g_current_level_index_m);
        while (space_load_in_progress_m == 0) {
            VU1_sendChain();
            VU1_swapChain();
            PutDrawBufferSmall();
            make_small_picture();
            PutDrawBufferLarge();
            UpdatePad();
            update_resident_gameplay_state();
            dispatch_game_state_update();
            memcard_update_state();
            Menu_RunStateHandler();
            VU1_syncChain(1);
            sce_gs_sync_v(0);
            game_frame_counter++;
            count_play_time();
            if (!is_loaded) {
                is_loaded = service_level_archive_load();
            }
        }
        if (!is_loaded) {
            do {
                flush_cache(0);
                sce_gs_sync_v(0);
                memcard_update_state();
                Menu_RunStateHandler();
                count_play_time();
            } while (service_level_archive_load() == 0);
        }
        while (memory_card_state_b.state != 2 || memory_card_state_b.job >= 0) {
            flush_cache(0);
            sce_gs_sync_v(0);
            memcard_update_state();
            Menu_RunStateHandler();
            count_play_time();
        }
    }
    sce_cd_sync(0);
    cd_read_state_b.updates_suspended = 0;
    DMAC_VIF1_Disable();
}
