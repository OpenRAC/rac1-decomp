/* The JP version. The shared one, in src/game/gameplay/freeze.c, says what it does. */
void update_mode_freeze(void) {
    FreezeScreen *screen;
    FreezeScreen *opened;
    int frames;
    int value; /* KEPT: the step of the race box, and then the handle of a number on the screen. */

    ((int (*)(void))sound_update)();
    screen = &mode_freeze_info;
    if (screen->open_timer != 0) {
        screen->open_timer--;
    }
    if (screen->card_timer != 0) {
        screen->card_timer--;
    }
    switch (mode_freeze_info.reason) {
        /* Cross or Circle goes on after 120 frames; the text for that shows up from 90 on. On Novalis the game saves
           then. */
        case FREEZE_SAVE_ICON:
            mode_freeze_info.frames++;
            frames = scale_game_frame_count(90);
            if (frames < mode_freeze_info.frames && mode_freeze_info.button_timer != 0) {
                mode_freeze_info.button_timer--;
            }
            opened = &mode_freeze_info;
            frames = scale_game_frame_count(120);
            if (frames < opened->frames && (pad0_pressed & (PAD_CROSS | PAD_CIRCLE))) {
                g_game_mode = GAME_MODE_PLAY;
                if (g_current_level_index == LEVEL_NOVALIS) {
                    memcard_Save(0, -1);
                }
            }
            break;
        /* Cross or Circle goes on to challenge mode without a save. */
        case FREEZE_SAVE_FAILED:
            mode_freeze_info.frames++;
            frames = scale_game_frame_count(30);
            if (frames < mode_freeze_info.frames && mode_freeze_info.button_timer != 0) {
                mode_freeze_info.button_timer--;
            }
            if (mode_freeze_info.button_timer == 0 && (pad0_pressed & (PAD_CROSS | PAD_CIRCLE))) {
                mode_freeze_flags &= ~CARD_FLAG_MESSAGE;
                memory_card_save_requests = 0;
                start_challenge_mode(-1);
                request_space_load(0);
                screen_globals_base[0] = 1;
            }
            break;
        /* The same when the card is gone. */
        case FREEZE_CARD_REMOVED:
            mode_freeze_info.frames++;
            frames = scale_game_frame_count(30);
            if (frames < mode_freeze_info.frames && mode_freeze_info.button_timer != 0) {
                mode_freeze_info.button_timer--;
            }
            if (mode_freeze_info.button_timer == 0 && (pad0_pressed & (PAD_CROSS | PAD_CIRCLE))) {
                memory_card_save_requests = 0;
                start_challenge_mode(-1);
                request_space_load(0);
                screen_globals_base[0] = 1;
            }
            break;
        /* Triangle leaves Giant Clank, Cross or Circle goes on. */
        case FREEZE_LEAVE_GIANT_CLANK: {
            int pressed = pad0_pressed;
            if (pressed & PAD_TRIANGLE) {
                Hero *hero = &g_hero;
                Moby *moby = hero->moby;
                moby->visible = 0;
                moby->collision = 0;
                moby->flags |= 1;
                Profile_Mark();
                noop_callback_k(hero->saved_pos_rot, hero->saved_pos_rot + 16, 0, 1);
                g_game_mode = GAME_MODE_PLAY;
            } else if (pressed & (PAD_CROSS | PAD_CIRCLE)) {
                g_game_mode = GAME_MODE_PLAY;
            }
            break;
        }
        /* 60 Hz, or back to 50. The first question may be refused. Without an answer to the second one within 600
           frames the picture goes back to 50 Hz. */
        case FREEZE_VIDEO_MODE:
            switch (mode_freeze_info.step) {
                case VIDEO_BOX_OPENS:
                    if (mode_freeze_info.open_timer == 0) {
                        mode_freeze_info.step = VIDEO_ASKS_TO_TRY;
                    }
                    break;
                case VIDEO_ASKS_TO_TRY: {
                    int pressed = pad0_pressed;
                    if (pressed & PAD_TRIANGLE) {
                        g_game_mode = mode_freeze_info.mode_before;
                    } else if (pressed & (PAD_CROSS | PAD_CIRCLE)) {
                        FadeToBlack(4);
                        requested_video_mode[0] = 0;
                        mode_freeze_info.step = VIDEO_ASKS_TO_KEEP;
                        mode_freeze_info.frames = scale_game_frame_count(600);
                    }
                    break;
                }
                case VIDEO_ASKS_TO_KEEP: {
                    int pressed;
                    if (mode_freeze_info.frames == 0 || --mode_freeze_info.frames == 0) {
                        mode_freeze_info.step = VIDEO_IS_BACK;
                        requested_video_mode[0] = 1;
                        break;
                    }
                    pressed = pad0_pressed;
                    if (pressed & PAD_TRIANGLE) {
                        FadeToBlack(4);
                        g_game_mode = mode_freeze_info.mode_before;
                        requested_video_mode[0] = 1;
                    } else if (pressed & (PAD_CROSS | PAD_CIRCLE)) {
                        g_game_mode = mode_freeze_info.mode_before;
                        requested_video_mode[0] = 0;
                    }
                    break;
                }
                case VIDEO_IS_BACK:
                    if (pad0_pressed & (PAD_CROSS | PAD_CIRCLE)) {
                        g_game_mode = mode_freeze_info.mode_before;
                    }
                    break;
                default:
                    g_game_mode = mode_freeze_info.mode_before;
                    break;
            }
            break;
        /* Triangle leaves the flight, Cross or Circle goes on. */
        case FREEZE_LEAVE_FLIGHT: {
            int pressed = pad0_pressed;
            occl_fallback_mode = OCCL_FALLBACK_OCTANT;
            if (pressed & PAD_TRIANGLE) {
                g_game_mode = GAME_MODE_PLAY;
                g_hero.ship_flags |= SHIP_IS_LEFT;
            } else if (pressed & (PAD_CROSS | PAD_CIRCLE)) {
                g_game_mode = GAME_MODE_PLAY;
            }
            break;
        }
        case FREEZE_TITLE_ONLY: {
            int pressed = pad0_pressed;
            occl_fallback_mode = OCCL_FALLBACK_OCTANT;
            if (pressed & (PAD_CROSS | PAD_CIRCLE)) {
                g_game_mode = GAME_MODE_PLAY;
            }
            break;
        }
        /* The box opens, waits for an answer and closes: first the text, then the box. Cross or Circle quits, Triangle
           goes on; after the last lap that is a new race. */
        case FREEZE_RACE:
            switch (mode_freeze_info.step) {
                case RACE_BOX_OPENS:
                    if (mode_freeze_info.box_size < 8) {
                        mode_freeze_info.box_size++;
                    } else if (mode_freeze_info.text_flash < 8) {
                        mode_freeze_info.text_flash++;
                    } else {
                        mode_freeze_info.step = RACE_BOX_WAITS;
                    }
                    break;
                case RACE_BOX_WAITS: {
                    int pressed = pad0_pressed;
                    if (pressed & (PAD_CROSS | PAD_CIRCLE)) {
                        mode_freeze_info.step = RACE_BOX_QUITS;
                    } else if (pressed & (PAD_START | PAD_TRIANGLE)) {
                        mode_freeze_info.step = RACE_BOX_CONTINUES;
                    }
                    break;
                }
                case RACE_BOX_QUITS:
                case RACE_BOX_CONTINUES:
                    if (mode_freeze_info.text_flash != 0) {
                        mode_freeze_info.text_flash--;
                        break;
                    }
                    if (mode_freeze_info.box_size != 0) {
                        mode_freeze_info.box_size--;
                        break;
                    }
                    value = mode_freeze_info.step;
                    if (value == RACE_BOX_QUITS) {
                        Hero *hero = &g_hero;
                        value = hero->trick_hud_handle;
                        if (value != -1) {
                            set_hud_element_flags(value, 0);
                            hero->trick_hud_handle = -1;
                        }
                        decrement_resource_counter();
                        frames = scale_game_frame_count(4200);
                        if (frames < hero->control_mode_timer) {
                            if (g_current_level_index == LEVEL_RILGAR) {
                                rilgar_hoverboard_races_finished++;
                            } else if (g_current_level_index == LEVEL_KALEBO3) {
                                kalebo3_hoverboard_races_finished++;
                            }
                        }
                        g_game_mode = GAME_MODE_PLAY;
                        Music_QueueTrack(0, 8);
                        noop_callback_k(race_quit_noop_vectors, race_quit_noop_vectors + 16, 0, 1);
                        break;
                    }
                    g_game_mode = GAME_MODE_PLAY;
                    {
                        Hero *hero = &g_hero;
                        if (hero->race_lap >= 3) {
                            hero->race_lap--;
                            hero->race_prize_giver->command = RACE_AGAIN;
                        }
                    }
                    break;
            }
            break;
        /* Not while the game looks at the card. The buttons count when button_timer is over; the no to the first two
           questions as soon as the box is open. The questions come from memcard_update_state. */
        case FREEZE_CARD:
            if (memory_card_state.card[0].request == 1) {
                break;
            }
            mode_freeze_info.frames++;
            frames = scale_game_frame_count(30);
            if (frames < mode_freeze_info.frames && mode_freeze_info.button_timer != 0) {
                mode_freeze_info.button_timer--;
            }
            switch (mode_freeze_state) {
                /* Cross or Circle: read. */
                case CARD_MENU_REMOVED:
                    if (mode_freeze_info.button_timer == 0 && (pad0_pressed & (PAD_CROSS | PAD_CIRCLE))) {
                        mode_freeze_flags &= ~CARD_FLAG_REMOVED;
                        g_game_mode = mode_freeze_info.mode_before;
                    }
                    break;
                /* Cross or Circle: format it. Triangle: no. */
                case CARD_MENU_ASK_FORMAT:
                    if (mode_freeze_info.button_timer == 0 && (pad0_pressed & (PAD_CROSS | PAD_CIRCLE))) {
                        mode_freeze_flags |= CARD_FLAG_FORMAT;
                        break;
                    }
                    if (mode_freeze_info.open_timer == 0 && (pad0_pressed & PAD_TRIANGLE)) {
                        refuse_card_question();
                        if (boot_level_active == 0) {
                            g_game_mode = mode_freeze_info.mode_before;
                        }
                    }
                    break;
                /* Cross or Circle: make a save. Triangle: no. */
                case CARD_MENU_ASK_CREATE:
                    if (mode_freeze_info.button_timer == 0 && (pad0_pressed & (PAD_CROSS | PAD_CIRCLE))) {
                        mode_freeze_flags |= CARD_FLAG_CREATE;
                        break;
                    }
                    if (mode_freeze_info.open_timer == 0 && (pad0_pressed & PAD_TRIANGLE)) {
                        refuse_card_question();
                        if (boot_level_active == 0) {
                            g_game_mode = mode_freeze_info.mode_before;
                        }
                    }
                    break;
                /* Cross or Circle: read. In a level the game starts again from the boot level. */
                case CARD_MENU_LOAD_FAILED:
                    if (mode_freeze_info.button_timer == 0 && (pad0_pressed & (PAD_CROSS | PAD_CIRCLE))) {
                        close_card_message();
                        if (boot_level_active != 0) {
                            g_game_mode = mode_freeze_info.mode_before;
                        } else {
                            memory_card_state.save_requests = 0;
                            space_load_level = -1;
                            space_load_pending = 1;
                            frame_drawing_stops = 1;
                        }
                    }
                    break;
                case CARD_MENU_FORMAT_FAILED:
                case CARD_MENU_CREATE_FAILED:
                case CARD_MENU_SAVE_FAILED:
                    if (mode_freeze_info.button_timer == 0 && (pad0_pressed & (PAD_CROSS | PAD_CIRCLE))) {
                        g_game_mode = mode_freeze_info.mode_before;
                        close_card_message();
                    }
                    break;
                /* Done: on to the page of the menu that was asked for. */
                case CARD_MENU_READY:
                case CARD_MENU_HAS_SAVE:
                    g_game_mode = mode_freeze_info.mode_before;
                    menu_system_next_page = mode_freeze_info.page;
                    break;
                case CARD_MENU_NO_SAVE:
                    if (freeze_prompt_override_flag == 0) {
                        break;
                    }
                    if (mode_freeze_info.button_timer == 0 && (pad0_pressed & PAD_TRIANGLE)) {
                        forget_card_request();
                        g_game_mode = mode_freeze_info.mode_before;
                    }
                    break;
                /* At the start of the game Cross or Circle plays without a save. Else as below. */
                case CARD_MENU_FULL: {
                    int pressed;
                    if (boot_level_active != 0 && freeze_prompt_override_flag == 0) {
                        if (mode_freeze_info.button_timer != 0) {
                            break;
                        }
                        pressed = pad0_pressed;
                        if (pressed & (PAD_CROSS | PAD_CIRCLE)) {
                            memcard_restore_new_game();
                            forget_and_refuse();
                            request_space_load(0);
                            screen_globals_base[0] = 1;
                            break;
                        }
                        if (pressed & PAD_TRIANGLE) {
                            forget_card_request();
                            g_game_mode = mode_freeze_info.mode_before;
                        }
                        break;
                    }
                    /* fall through */
                }
                /* Triangle goes back. */
                case CARD_MENU_START:
                case CARD_MENU_UNFORMATTED:
                    if (mode_freeze_info.button_timer == 0 && (pad0_pressed & PAD_TRIANGLE)) {
                        forget_card_request();
                        g_game_mode = mode_freeze_info.mode_before;
                    }
                    break;
                /* Cross or Circle plays without a save, Triangle goes back. */
                case CARD_MENU_BEGIN_UNFORMATTED:
                case CARD_MENU_BEGIN_NO_SAVE: {
                    int pressed;
                    if (mode_freeze_info.button_timer != 0) {
                        break;
                    }
                    pressed = pad0_pressed;
                    if (pressed & (PAD_CROSS | PAD_CIRCLE)) {
                        memcard_restore_new_game();
                        forget_and_refuse();
                        request_space_load(0);
                        screen_globals_base[0] = 1;
                        break;
                    }
                    if (pressed & PAD_TRIANGLE) {
                        mode_freeze_flags |= CARD_FLAG_NO;
                        g_game_mode = mode_freeze_info.mode_before;
                    }
                    break;
                }
                /* No card. At the start of the game Cross or Circle plays without a save; before challenge mode Cross
                   or Circle starts it without one. Triangle goes back. */
                case CARD_MENU_CHECK_CARD:
                    if (boot_level_active != 0) {
                        if (freeze_prompt_override_flag == 0) {
                            PadState *pad;

                            if (mode_freeze_info.button_timer != 0) {
                                break;
                            }
                            pad = &g_controller_state;
                            if (pad->pressed & (PAD_CROSS | PAD_CIRCLE)) {
                                memcard_restore_new_game();
                                forget_card_request();
                                request_space_load(0);
                                screen_globals_base[0] = 1;
                            }
                            if (mode_freeze_info.button_timer != 0) {
                                break;
                            }
                            if (pad->pressed & PAD_TRIANGLE) {
                                refuse_card_question();
                                g_game_mode = mode_freeze_info.mode_before;
                            }
                            break;
                        }
                    } else if (pause_restart_reset_flag != 0) {
                        int pressed;

                        if (mode_freeze_info.button_timer != 0) {
                            break;
                        }
                        pressed = pad0_pressed;
                        if (pressed & PAD_TRIANGLE) {
                            g_game_mode = mode_freeze_info.mode_before;
                            refuse_card_question();
                        }
                        if (pressed & (PAD_CROSS | PAD_CIRCLE)) {
                            start_challenge_mode(-1);
                            request_space_load(0);
                            screen_globals_base[0] = 1;
                        }
                        break;
                    }
                    if (mode_freeze_info.button_timer != 0) {
                        break;
                    }
                    if (pad0_pressed & PAD_TRIANGLE) {
                        refuse_card_question();
                        g_game_mode = mode_freeze_info.mode_before;
                    }
                    break;
                /* At the start of the game there is nothing more to ask. */
                case CARD_MENU_FORMATTED:
                    if (boot_level_active == 0 || (mode_freeze_flags & (CARD_FLAG_SAVE | CARD_FLAG_LOAD)) != 0) {
                        break;
                    }
                    g_game_mode = mode_freeze_info.mode_before;
                    break;
            }
            break;
    }
    /* The menu is over: the sounds and the music go on. */
    if ((unsigned int)(g_game_mode - GAME_MODE_MENU) >= 2) {
        snd_ContinueAllSoundsInGroup(29);
        music_Unpause();
        snd_FlushSoundCommands();
    }
}
