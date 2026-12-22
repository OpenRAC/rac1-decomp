/* The JP version. The shared one, in src/game/gameplay/freeze.c, says what it does. */
void mode_freeze_init(int reason, int page, int auto_save) {
    FreezeScreen *screen = &mode_freeze_info;

    screen->auto_save = auto_save;
    if (g_game_mode != GAME_MODE_MENU) {
        snd_PauseAllSoundsInGroup(29);
        music_Pause(0);
    }
    screen->page = page;
    screen->mode_before = g_game_mode;
    g_game_mode = GAME_MODE_MESSAGE;
    screen->reason = reason;
    screen->card_timer = 0;
    switch (reason) {
        case FREEZE_RACE: {
            FreezeScreen *screen = &mode_freeze_info;
            screen->title = msg_string(TEXT_QUIT_RACE);
            screen->line1 = msg_string(TEXT_QUIT_CROSS);
            screen->line2 = msg_string(TEXT_CONTINUE_CIRCLE);
            screen->open_timer = 0;
            screen->step = RACE_BOX_OPENS;
            screen->box_size = 0;
            screen->text_flash = 0;
            screen->unk_28 = 0;
            break;
        }
        case FREEZE_TITLE_ONLY: {
            int text = msg_string(TEXT_CONTINUE_CIRCLE);
            FreezeScreen *screen = &mode_freeze_info;
            screen->title = text;
            screen->line1 = 0;
            screen->open_timer = 0;
            break;
        }
        case FREEZE_LEAVE_FLIGHT:
        case FREEZE_LEAVE_GIANT_CLANK: {
            FreezeScreen *screen = &mode_freeze_info;
            screen->title = msg_string(TEXT_QUIT_QUESTION);
            screen->line1 = msg_string(TEXT_EXIT);
            screen->line2 = msg_string(TEXT_CONTINUE_CIRCLE);
            screen->open_timer = 0;
            break;
        }
        case FREEZE_SAVE_ICON: {
            FreezeScreen *screen = &mode_freeze_info;
            push_help_history(HELP_SAVE_ICON);
            screen->open_timer = scale_game_frame_count(30);
            screen->frames = 0;
            screen->button_timer = scale_game_frame_count(30);
            break;
        }
        case FREEZE_CARD_REMOVED:
        case FREEZE_SAVE_FAILED: {
            FreezeScreen *screen = &mode_freeze_info;
            screen->open_timer = scale_game_frame_count(30);
            screen->frames = -1;
            screen->button_timer = scale_game_frame_count(30);
            break;
        }
        case FREEZE_CARD: {
            FreezeScreen *screen = &mode_freeze_info;
            screen->open_timer = scale_game_frame_count(30);
            screen->frames = -1;
            screen->button_timer = scale_game_frame_count(30);
            memory_card_request = CARD_MENU_START;
            screen->card_timer = scale_game_frame_count(10);
            break;
        }
        case FREEZE_VIDEO_MODE: {
            int frames = scale_game_frame_count(30);
            FreezeScreen *screen = &mode_freeze_info;
            screen->open_timer = frames;
            screen->step = VIDEO_BOX_OPENS;
            break;
        }
        default:
            screen->open_timer = 120;
            screen->line1 = 0;
            screen->line2 = 0;
            screen->title = 0;
            break;
    }
}
