/* The JP version. The shared one, in src/game/ui/pause.c, says what it does. */
int update_timed_menu_sequence(MenuScreen *screen) {
    PadState *pad = &g_controller_state;
    MenuSystem *menu = &menu_system;
    int fast = (*(long *)&pad->held & (PAD_L2 | PAD_R2 | PAD_L1 | PAD_R1)) == (PAD_L2 | PAD_R2 | PAD_L1 | PAD_R1);
    int before;

    if (menu->unkDC == 0 || (fast && (pad->held & PAD_TRIANGLE))) {
        if (pad->pressed_unmasked & PAD_MENU_CLOSE) {
            if (menu->close_locked == 0) {
                return 1;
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
    }
    before = screen->data.textbox.countdown;
    screen->data.textbox.countdown = before - 1;
    if (fast) {
        screen->data.textbox.countdown = before - 2;
    }
    if (screen->data.textbox.countdown < 0) {
        screen->data.textbox.countdown = 0;
    }
    switch (screen->data.textbox.step) {
        case CREDITS_START:
            screen->data.textbox.step++;
            screen->data.textbox.countdown = scale_game_frame_count(180);
            screen->data.textbox.scroll = 0;
            timed_sequence_title_id = TEXT_CREDITS_INSOMNIAC;
            screen->data.textbox.text_list = timed_sequence_page1;
            break;
        case CREDITS_INSOMNIAC:
        case CREDITS_SONY_AMERICA:
        case CREDITS_SONY_EUROPE:
        case CREDITS_VOICE_ACTORS:
        case CREDITS_THANKS:
            if (screen->data.textbox.countdown != 0) {
                return 0;
            }
            screen->data.textbox.scroll_done = 0;
            screen->data.textbox.step++;
            break;
        case CREDITS_INSOMNIAC_MOVES:
        case CREDITS_SONY_AMERICA_MOVES:
        case CREDITS_SONY_EUROPE_MOVES:
        case CREDITS_VOICE_ACTORS_MOVES:
        case CREDITS_THANKS_MOVES:
            before = screen->data.textbox.scroll;
            screen->data.textbox.scroll = before + 10;
            if (fast) {
                screen->data.textbox.scroll = before + 20;
            }
            if (screen->data.textbox.scroll_done == 0) {
                return 0;
            }
            screen->data.textbox.countdown = scale_game_frame_count(180);
            screen->data.textbox.step++;
            break;
        case CREDITS_MARK_CERNY:
            if (screen->data.textbox.countdown != 0) {
                return 0;
            }
            screen->data.textbox.step = CREDITS_SONY_AMERICA;
            screen->data.textbox.countdown = scale_game_frame_count(180);
            screen->data.textbox.scroll = 0;
            timed_sequence_title_id = TEXT_CREDITS_SONY_AMERICA;
            screen->data.textbox.text_list = timed_sequence_page2;
            break;
        case CREDITS_INSOMNIAC_ENDS:
            if (screen->data.textbox.countdown != 0) {
                return 0;
            }
            timed_sequence_title_id = TEXT_CREDITS_CERNY_GAMES;
            screen->data.textbox.text_id = TEXT_CREDITS_MARK_CERNY;
            screen->data.textbox.countdown = scale_game_frame_count(240);
            screen->data.textbox.scroll = 0;
            screen->data.textbox.step++;
            break;
        case CREDITS_SONY_AMERICA_ENDS:
            if (screen->data.textbox.countdown != 0) {
                return 0;
            }
            timed_sequence_title_id = TEXT_CREDITS_SONY_EUROPE;
            screen->data.textbox.text_list = timed_sequence_page3;
            screen->data.textbox.countdown = scale_game_frame_count(240);
            screen->data.textbox.scroll = 0;
            screen->data.textbox.step++;
            break;
        case CREDITS_SONY_EUROPE_ENDS:
            if (screen->data.textbox.countdown != 0) {
                return 0;
            }
            timed_sequence_title_id = TEXT_CREDITS_MUSIC_BY;
            screen->data.textbox.text_id = TEXT_CREDITS_COMPOSER;
            screen->data.textbox.countdown = scale_game_frame_count(240);
            screen->data.textbox.scroll = 0;
            screen->data.textbox.step++;
            break;
        case CREDITS_COMPOSER:
            if (screen->data.textbox.countdown != 0) {
                return 0;
            }
            screen->data.textbox.countdown = scale_game_frame_count(180);
            screen->data.textbox.scroll = 0;
            timed_sequence_title_id = TEXT_CREDITS_VOICE_ACTORS;
            screen->data.textbox.text_list = timed_sequence_page4;
            screen->data.textbox.step = CREDITS_VOICE_ACTORS;
            break;
        case CREDITS_VOICE_ACTORS_ENDS:
            if (screen->data.textbox.countdown != 0) {
                return 0;
            }
            timed_sequence_title_id = 0;
            screen->data.textbox.text_id = TEXT_CREDITS_NAUGHTY_DOG;
            screen->data.textbox.countdown = scale_game_frame_count(240);
            screen->data.textbox.scroll = 0;
            screen->data.textbox.step++;
            break;
        case CREDITS_NAUGHTY_DOG:
            if (screen->data.textbox.countdown != 0) {
                return 0;
            }
            screen->data.textbox.countdown = scale_game_frame_count(180);
            screen->data.textbox.scroll = 0;
            timed_sequence_title_id = TEXT_CREDITS_SPECIAL_THANKS;
            screen->data.textbox.text_list = timed_sequence_page5;
            screen->data.textbox.step = CREDITS_THANKS;
            break;
        case CREDITS_THANKS_ENDS:
            if (screen->data.textbox.countdown != 0) {
                return 0;
            }
            timed_sequence_title_id = 0;
            screen->data.textbox.text_id = TEXT_CREDITS_NO_CHICKENS_HARMED;
            {
                /* KEPT: a pointer; with the field itself the step is read before the title is set. */
                s32 *step = &screen->data.textbox.step;
                *step = *step + 1;
            }
            screen->data.textbox.countdown = scale_game_frame_count(300);
            break;
        case CREDITS_LAST:
            if (screen->data.textbox.countdown != 0) {
                return 0;
            }
            {
                MenuSystem *menu = &menu_system;
                if (menu->unkDC != 0) {
                    return 1;
                }
            }
            break;
    }
    return 0;
}
