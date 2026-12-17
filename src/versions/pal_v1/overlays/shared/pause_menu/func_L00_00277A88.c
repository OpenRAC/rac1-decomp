/* The PAL v1.00 version. The shared one, in src/overlays/shared/pause_menu.c, says what it does. */
void update_pause_menu(void) {
    MenuPage *next;
    MenuScreen *focus;
    MenuScreen *screen;
    int v;
    int i, mode;
    int turn_back;
    int k;
    int j;
    MenuScreen **screens;

    level_menu_system.update_count = level_menu_system.update_count + 1;
    switch (level_menu_system.state) {
        case MENU_MAIN:
        case 26:
        case 30:
        case 31:
            level_game_clock_paused = 1;
            break;
    }
    if (level_menu_system.state == MENU_CLOSING) {
        if (level_menu_system.timer != 0) {
            level_menu_system.timer = level_menu_system.timer - 1;
            if (level_menu_system.timer != 0) {
                return;
            }
        }
        if (cd_read_state.read_state != 0) {
            return;
        }
        level_vu1_chain_reserved_bytes = 0x1E000;
        select_level_vu_chain();
        qcopy(&g_debug_camera[0], &level_menu_system.saved_camera_pos);
        qcopy(&g_debug_camera[1], &level_menu_system.saved_camera_rot);
        render_view_tan_half_fov = level_menu_system.saved_tan_half_fov;
        select_moby_context(0);
        if (level_menu_system.unk140 != 0) {
            loaded_swap_moby_class_set = -1;
            select_world_object_resource_tables(level_menu_system.unk140, level_menu_system.last_resource_table_toggle);
        }
        UpdateFog();
        skip_frame = 1;
        level_menu_system.help_text_buffer = 0;
        level_menu_system.unk10C = 0;
        level_menu_system.unk104 = 0;
        level_menu_system.background = 0;
        if (level_menu_system.close_request == MENU_CLOSE_TRAVEL) {
            MapState *map = &map_menu_state;
            STUB_printf(level_transition_target_fmt, map->level);
            prepare_target_level_transition(map->level);
        } else if (level_menu_system.close_request == MENU_CLOSE_MOVIE) {
            mode = decode_mode;
            decode_mode = 2;
            level_menu_system.saved_decode_mode = mode;
            FadeToBlack(scale_ticks(16));
            cinematic_mode = GAME_MODE_PLAY;
            PlayMovieEntryIfIdle(level_menu_system.action_value);
        } else if (level_menu_system.close_request == MENU_CLOSE_MOVIE_IN_LANGUAGE) {
            mode = decode_mode;
            decode_mode = 1;
            level_menu_system.saved_decode_mode = mode;
            FadeToBlack(scale_ticks(16));
            cinematic_mode = GAME_MODE_PLAY;
            queue_movie_with_game_language(level_menu_system.action_value);
        } else if (level_menu_system.close_request == MENU_CLOSE_MOVIE_LANGUAGE_0) {
            mode = decode_mode;
            decode_mode = 1;
            level_menu_system.saved_decode_mode = mode;
            FadeToBlack(scale_ticks(16));
            cinematic_mode = GAME_MODE_PLAY;
            queue_language_zero_movie(level_menu_system.action_value);
        } else if (level_menu_system.close_request == MENU_CLOSE_SCENE) {
            mode = decode_mode;
            decode_mode = 1;
            level_menu_system.saved_decode_mode = mode;
            FadeToBlack(scale_ticks(16));
            cinematic_mode = GAME_MODE_PLAY;
            start_scene(level_menu_system.action_value);
        } else if (level_menu_system.close_request == MENU_CLOSE_SLIDESHOW) {
            mode = decode_mode;
            level_menu_system.saved_decode_mode = mode;
            FadeToBlack(scale_ticks(16));
            cinematic_mode = GAME_MODE_PLAY;
            start_slideshow();
        } else {
            cinematic_mode = GAME_MODE_PLAY;
        }
        snd_ContinueAllSoundsInGroup(29);
        if (level_menu_system.close_request != MENU_CLOSE_TRAVEL) {
            music_Unpause();
        }
        snd_FlushSoundCommands();
        sound_update();
        return;
    }
    v = level_menu_system.state;
    if (v == MENU_OPEN || v == MENU_OPEN_MAP || v == MENU_OPEN_PLANETS || v == 17 || v == MENU_OPEN_GAME_WON ||
        v == 45 || v == 35) {
        initialize_pause_menu();
    }
    if ((mode_freeze_flags & CARD_FLAG_REMOVED) && !(cinematic_mode_frames < 8)) {
        ((void (*)(int, MenuPage *))mode_freeze_init)(3, level_menu_system.current);
        return;
    }
    process_unlock_code_input();
    if (level_menu_system.state == MENU_SWITCHING) {
        level_menu_system.timer = (level_menu_system.timer < 1) ? 0 : level_menu_system.timer - 1;
        if (level_menu_system.timer == 0) {
            next = level_menu_system.next;
            level_menu_system.next = 0;
            level_menu_system.current = next;
            level_menu_system.state = next->state;
            for (i = 0; i < MENU_PANELS; i++) {
                screen = level_menu_system.current->screens[i];
                if (screen != 0 && screen->enter != 0) {
                    screen->enter(screen, 0);
                }
            }
            goto update_screens;
        }
    } else if (level_menu_system.next != 0) {
        if (level_menu_system.current == level_menu_system.next) {
            Moby_PlaySound(3, 17, pause_menu_panel_mobys[0]);
        } else {
            Moby_PlaySound(4, 17, pause_menu_panel_mobys[0]);
        }
        for (i = 0; i < MENU_PANELS; i++) {
            screen = level_menu_system.current->screens[i];
            if (screen != 0 && screen->leave != 0) {
                screen->leave(screen, 0);
            }
        }
        /* The panels turn backward to the page before, and when a page comes again, but not for a few pages. */
        turn_back = (level_menu_system.next == level_menu_system.current->back);
        if (level_menu_system.current == level_menu_system.next &&
            level_menu_system.current != &pause_menu_game_won_page &&
            level_menu_system.current != &pause_menu_no_toggle_page_4 &&
            level_menu_system.current != &pause_menu_no_toggle_page_5 &&
            level_menu_system.current != &pause_menu_no_toggle_page_1 &&
            level_menu_system.current != &pause_menu_no_toggle_page_3 &&
            level_menu_system.current != &pause_menu_no_toggle_page_2) {
            if (level_menu_system.state != 35) {
                turn_back = turn_back ^ 1;
            }
        }
        for (j = 0; j < MENU_PANELS; j++) {
            if (level_menu_system.next->screens[j] != 0) {
                level_menu_system.next->screens[j]->moby = (s32)pause_menu_panel_mobys[j];
            }
            if (turn_back) {
                int anim = level_menu_system.current->moby_anims[j];
                Moby *panel = pause_menu_panel_mobys[j];
                MobySetAnimation(panel, anim, panel->pclass->seqs[anim]->nframes - 1);
                pause_menu_panel_mobys[j]->anim_speed = -1.0f;
            } else {
                MobySetAnimation(pause_menu_panel_mobys[j], level_menu_system.next->moby_anims[j], 0);
                pause_menu_panel_mobys[j]->anim_speed = 1.0f;
            }
        }
        level_menu_system.state = MENU_SWITCHING;
        level_menu_system.timer = 12;
        level_menu_system.previous = level_menu_system.current;
        level_menu_system.current = 0;
    }
update_screens:
    if (level_menu_system.current != 0) {
        screens = level_menu_system.current->screens;
        for (k = 0; k < MENU_PANELS; k++) {
            if (screens != 0 && screens[k] != 0 && screens[k]->update != 0) {
                if (screens[k]->update(screens[k]) != 0) {
                    level_menu_system.close_request =
                        ((unsigned int)(level_menu_system.state - MENU_PLANETS) < 2) ? MENU_CLOSE_TRAVEL : MENU_CLOSE;
                }
            }
        }
        if (level_menu_system.current != 0 && level_menu_system.current->pending_focus != 0) {
            focus = level_menu_system.current->focus;
            if (focus->leave != 0) {
                focus->leave(focus, 1);
            }
            level_menu_system.current->focus = level_menu_system.current->pending_focus;
            level_menu_system.current->pending_focus = 0;
            focus = level_menu_system.current->focus;
            if (focus->enter != 0) {
                focus->enter(focus, 1);
            }
        }
    }
    update_visible_resident_objects();
    sound_update();
    if (level_menu_system.close_request != MENU_STAYS_OPEN) {
        close_pause_menu();
    }
}
