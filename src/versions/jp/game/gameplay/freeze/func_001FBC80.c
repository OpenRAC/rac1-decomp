/* The JP version. The shared one, in src/game/gameplay/freeze.c, says what it does. */
void mode_freeze_init(int arg0, int arg1, int arg2) {
    char *s = mode_freeze_info;

    *(int *)(s + 0x30) = arg2;
    if (g_game_mode != 3) {
        snd_PauseAllSoundsInGroup(29);
        music_Pause(0);
    }
    *(int *)(s + 0x18) = arg1;
    *(int *)(s + 0x14) = g_game_mode;
    g_game_mode = 4;
    *(int *)s = arg0;
    *(int *)(s + 0x2C) = 0;
    switch (arg0) {
        case 0: {
            char *p = mode_freeze_info;
            *(int *)(p + 8) = msg_string(TEXT_QUIT_RACE);
            *(int *)(p + 0xC) = msg_string(TEXT_QUIT_CROSS);
            *(int *)(p + 0x10) = msg_string(TEXT_CONTINUE_CIRCLE);
            *(int *)(p + 4) = 0;
            *(int *)(p + 0x1C) = 0;
            *(int *)(p + 0x20) = 0;
            *(int *)(p + 0x24) = 0;
            *(int *)(p + 0x28) = 0;
            break;
        }
        case 2: {
            int v = msg_string(TEXT_CONTINUE_CIRCLE);
            char *p = mode_freeze_info;
            *(int *)(p + 8) = v;
            *(int *)(p + 0xC) = 0;
            *(int *)(p + 4) = 0;
            break;
        }
        case 1:
        case 4: {
            char *p = mode_freeze_info;
            *(int *)(p + 8) = msg_string(TEXT_QUIT_QUESTION);
            *(int *)(p + 0xC) = msg_string(TEXT_EXIT);
            *(int *)(p + 0x10) = msg_string(TEXT_CONTINUE_CIRCLE);
            *(int *)(p + 4) = 0;
            break;
        }
        case 5: {
            char *p = mode_freeze_info;
            push_help_history(HELP_SAVE_ICON);
            *(int *)(p + 4) = scale_game_frame_count(30);
            *(int *)(p + 0x20) = 0;
            *(int *)(p + 0x24) = scale_game_frame_count(30);
            break;
        }
        case 7:
        case 8: {
            char *p = mode_freeze_info;
            *(int *)(p + 4) = scale_game_frame_count(30);
            *(int *)(p + 0x20) = -1;
            *(int *)(p + 0x24) = scale_game_frame_count(30);
            break;
        }
        case 3: {
            char *p = mode_freeze_info;
            *(int *)(p + 4) = scale_game_frame_count(30);
            *(int *)(p + 0x20) = -1;
            *(int *)(p + 0x24) = scale_game_frame_count(30);
            memory_card_request = 3;
            *(int *)(p + 0x2C) = scale_game_frame_count(10);
            break;
        }
        case 6: {
            int v = scale_game_frame_count(30);
            char *p = mode_freeze_info;
            *(int *)(p + 4) = v;
            *(int *)(p + 0x1C) = 0;
            break;
        }
        default:
            *(int *)(s + 4) = 120;
            *(int *)(s + 0xC) = 0;
            *(int *)(s + 0x10) = 0;
            *(int *)(s + 8) = 0;
            break;
    }
}
