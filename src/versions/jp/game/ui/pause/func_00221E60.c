/* The JP version. The shared one, in src/game/ui/pause.c, says what it does. */
int update_menu_option_list(MenuScreen *screen) {
    MenuSystem *menu = &menu_system;
    int has_focus = menu->current->focus == screen;

    if (screen->data.options.fade_timer != 0) {
        int left = screen->data.options.fade_timer - 1;
        screen->data.options.fade_timer = left;
        gFade = (float)(left < 5 ? left : 4) * 0.25f;
        return 0;
    }
    if (!has_focus) {
        return 0;
    }
    /* KEPT: the pointers to the pad and the menu in each block; with one for the function other registers are used. */
    {
        PadState *pad = &g_controller_state;
        if (pad->pressed_unmasked & PAD_MENU_CLOSE) {
            if (menu->close_locked == 0) {
                return 1;
            }
        }
    }
    {
        PadState *pad = &g_controller_state;
        if (pad->pressed_unmasked & PAD_TRIANGLE) {
            MenuSystem *menu = &menu_system;
            MenuPage *back = menu->current->back;
            if (back != 0) {
                menu->next = back;
                return 0;
            }
            if (menu->close_locked == 0) {
                return -1;
            }
        }
    }
    {
        PadState *pad = &g_controller_state;
        int before = screen->data.options.selection;
        if ((pad->pressed_unmasked & PAD_UP) && before != 0) {
            screen->data.options.selection = before - 1;
        }
        {
            PadState *pad = &g_controller_state;
            if (pad->pressed_unmasked & PAD_DOWN) {
                int selection = screen->data.options.selection;
                if (screen->data.options.list[selection + 1].text != 0) {
                    screen->data.options.selection = selection + 1;
                }
            }
        }
        {
            PadState *pad = &g_controller_state;
            if (pad->pressed_unmasked & (PAD_CROSS | PAD_CIRCLE)) {
                Moby_PlaySound(0, 17, screen->moby);
                if (screen->data.options.list[screen->data.options.selection].flags & MENU_OPTION_VIDEO_MODE) {
                    if (*(u8 *)&requested_video_mode) {
                        MenuSystem *menu = &menu_system;
                        mode_freeze_init(FREEZE_VIDEO_MODE, menu->current, 0);
                    } else {
                        FadeToBlack(4);
                        screen->data.options.fade_timer = scale_game_frame_count(16);
                        *(u8 *)&requested_video_mode = !*(u8 *)&requested_video_mode;
                    }
                } else {
                    u8 *flag = screen->data.options.list[screen->data.options.selection].flag;
                    if (flag != 0) {
                        *flag = !*flag;
                    }
                }
            }
        }
        if (screen->data.options.selection != before) {
            Moby_PlaySound(1, 17, screen->moby);
        }
    }
    return 0;
}
