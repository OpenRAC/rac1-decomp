extern MemoryCardState memory_card_state;
/* The PAL v1.00 version. The shared one, in src/overlays/shared/level_runtime_and_menus.c, says what it does. */
void run_level_main_loop(void) {
    int i;
    int game_mode;
    int reload;
    int respawn;
    int one;
    int per;
    MemoryCardState *card;

    /* Clears the memory of the level: 16 bytes at a time when it is aligned. */
    if (((level_bss_end_r - level_bss_start_r) & 0xF) == 0 && ((unsigned int)level_bss_start_r & 0xF) == 0) {
        FastMemZero16(level_bss_start_r, level_bss_end_r - level_bss_start_r);
    } else {
        STUB_printf_r(level_bss_unaligned_msg_r);
        for (i = 0; i < level_bss_end_r - level_bss_start_r; i++) {
            level_bss_start_r[i] = 0;
        }
    }
    init_stash();
    cinematic_mode_frames_r = 0;
    cinematic_mode_r = GAME_MODE_SPACE;
    one = 1;
    init_level_runtime_state();
    cd_read_state_r.primary.track = 0;
    load_level_archive_resources(1, 0);
    gDebugFreeCamLvl_r.run_flags = DEBUG_RUN_ALL;
    gDebugFreeCamLvl_r.television_mode = pal_mode_r;
    gDebugFreeCamLvl_r.scene = -1;
    gDebugFreeCamLvl_r.column = one;
    gDebugFreeCamLvl_r.actuator = one;
    reset_draw_config();
    initialize_level_map_archive_r();
    init_hud();
    load_misc_animations_into_stash();
    prepare_level_entry_transition();
    rendered_frame_count_r = 0;
    sce_gs_sync_v(0);
    PutDispBuffer();
    music_StartTrack(cd_read_state_r.primary.track, 1, 1024);
    /* The music waits for the end of the flight, but not on Novalis until Kerwan is open. */
    if ((g_current_level_index_r == one && level_available_base_r[0] == 0) ||
        (g_current_level_index_r == LEVEL_VELDIN1 && VELDIN_MUSIC_FLAG != 0)) {
        music_Unpause();
    } else {
        music_Pause(0);
    }
    if (level_visit_state_r[g_current_level_index_r] == 0) {
        level_visit_state_r[g_current_level_index_r] = 1;
    }
    /* The visits are counted in the table of the items: the row of the item with the number of this level. */
    if (item_usage_r[g_current_level_index_r].count < 0xFFFF) {
        item_usage_r[g_current_level_index_r].count++;
    }
    per = 600;
    if (scale_ticks(gameplay_event_frame_count_r) / per > item_usage_r[g_current_level_index_r].last_time) {
        item_usage_r[g_current_level_index_r].last_time = scale_ticks(gameplay_event_frame_count_r) / 600;
    }
    item_usage_r[g_current_level_index_r].level_mask =
        item_usage_r[g_current_level_index_r].level_mask | (1 << g_current_level_index_r) | 0x80000000;
    snd_reenable_command_flush();

    while (level_loop_exit_requested_r == 0) {
        reload = 0;
        respawn = 0;
        frm_clock_time_r += (unsigned int)EE_TIMER1_COUNT;
        EE_TIMER1_COUNT = 0;
        frame_roll_counter();
        skip_frame_r = 0;
        VU1_sendChain();
        VU1_swapChain();
        PutDrawBufferSmall();
        AA_BlurPass();
        PutDrawBufferLarge();
        snd_FlushSoundCommands();
        game_mode = cinematic_mode_r;
        switch (game_mode) {
            case GAME_MODE_DEBUG_MENU:
                UpdatePadL00();
                update_debug_menu();
                draw_debug_menu();
                break;
            case GAME_MODE_PLAY:
                UpdatePadL00();
                handle_pause_input();
                draw_debug_profiler_if_enabled();
                break;
            case GAME_MODE_MOVIE:
                play_queued_movie();
                break;
            case GAME_MODE_CUTSCENE:
                UpdatePadL00();
                update_cutscene_playback();
                prepare_debug_profiler_render();
                break;
            case GAME_MODE_MENU:
                UpdatePadL00();
                update_pause_menu();
                draw_page_contents();
                break;
            case GAME_MODE_MESSAGE:
                UpdatePadL00();
                update_mode_freeze();
                draw_dialog_background_and_text();
                break;
            case GAME_MODE_VENDOR:
                UpdatePadL00();
                update_vendor_menu();
                draw_vendor_screen();
                break;
            case GAME_MODE_SPACE:
                UpdatePadL00();
                update_resident_gameplay_state();
                dispatch_game_state_update();
                break;
            case GAME_MODE_SLIDESHOW:
                UpdatePadL00();
                update_slideshow();
                draw_framebuffer_with_timed_text();
                break;
        }
        if (cinematic_mode_r != game_mode) {
            cinematic_mode_frames_r = 0;
        } else {
            cinematic_mode_frames_r = cinematic_mode_frames_r + 1;
        }
        if (skip_frame_r != 0) {
            VU1_syncChain(1);
            VU1_initChain();
            continue;
        }
        memcard_update_state();
        Menu_RunStateHandler_r();
        /* A job on the card runs: shows an icon that turns. */
        if ((card = &memory_card_state)->state >= 3 || card->job >= 0) {
            if (level_menu_system.card_icon_hidden == 0) {
                int turn_frames = 55;
                float size;
                float angle;
                int frame;

                SetupGifPaging(0);
                size = 272.0f;
                VU1_addGSregister(GS_REG_TEST, GS_TEST_ALPHA(4) | GS_DEPTH_ALWAYS);
                frame = GetIconFrame(HUD_ICON_CONTINUE, 0);
                draw_hud_sprite(frame, 50, 300, 64, 64, 128);
                angle = (float)(rendered_frame_count_r % turn_frames) * -DEG(360) / (float)turn_frames;
                draw_rotated_sprite_r(1312.0f, 5312.0f, 64, 64, GetFrameTex(GetIconFrame(HUD_ICON_CONTINUE, 1)), size,
                                      size, angle);
                DoGifPaging();
            }
        }
        level_menu_system.card_icon_hidden = 0;
        flush_debug_text_queue();
        Profile_MarkL00_b(level_main_loop_profile_label_r, 16);
        Profile_MarkL00_c(level_main_loop_profile_label_r, 16);
        VU1_syncChain(1);
        {
            cpu_frame_load_r =
                IntToFloat(EE_TIMER1_COUNT) / (pal_mode_r != 0 ? (float)FRAME_TICKS_50HZ : (float)FRAME_TICKS_60HZ);
        }
        if (cinematic_mode_r == GAME_MODE_PLAY && gDebugFreeCamLvl_r.profiler_mode != 0) {
            Profile_MarkL00_end();
        }
        if (g_hero.fall_fade_pending == 0) {
            int now = cinematic_mode_r;

            if (now == GAME_MODE_PLAY || now == GAME_MODE_CUTSCENE) {
                int frame_ticks = FRAME_TICKS_60HZ;

                if (pal_mode_r != 0) {
                    frame_ticks = FRAME_TICKS_50HZ;
                }
                /* The frame took too long: runs the game once more without drawing, to keep its speed. */
                if (frame_ticks < EE_TIMER1_COUNT) {
                    if (now == GAME_MODE_PLAY) {
                        UpdatePadL00();
                        handle_pause_input();
                    } else if (now == GAME_MODE_CUTSCENE && cutscene_unk50 == 0) {
                        UpdatePadL00();
                        update_cutscene_playback();
                    }
                }
                sce_gs_sync_v(0);
                rendered_frame_count_r = rendered_frame_count_r + 1;
                tick_space_transition();
                level_game_clock_paused_r = 0;
            } else {
                sce_gs_sync_v(0);
                rendered_frame_count_r = rendered_frame_count_r + 1;
                tick_space_transition();
                level_game_clock_paused_f = 0.0f;
            }
        }
        ResetGsRegistersPr();
        if (cinematic_mode_r == GAME_MODE_PLAY && g_hero.fall_fade_pending != 0) {
            reload = 1;
            respawn = 1;
        }
        if (reload != 0) {
            VU1_initChain();
            snd_reset_state_and_flush_commands();
            snd_FlushSoundCommands();
            sound_StopAllSounds();
            music_Stop();
            load_level_archive_resources(0, respawn);
            cinematic_mode_r = GAME_MODE_PLAY;
            music_StartTrack(cd_read_state_r.primary.track, 1, 1024);
            init_hud();
        }
        per = 600;
        if (scale_ticks(gameplay_event_frame_count_r) / per > item_usage_r[g_current_level_index_r].last_time) {
            item_usage_r[g_current_level_index_r].last_time = scale_ticks(gameplay_event_frame_count_r) / 600;
        }
    }
    DoSpaceTransition();
}
