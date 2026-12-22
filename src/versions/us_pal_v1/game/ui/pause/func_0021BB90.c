extern int mode_freeze_state MACRO_ADDR;
/* The PAL v1.00 version. The shared one, in src/game/ui/pause.c, says what it does. */
s32 update_menu_entry_actions(MenuScreen *menu) {
    s32 focused;
    s32 entry_index;
    s32 entry_count;
    s32 previous_selection;
    s32 flags;
    s32 buttons;
    s16 fade_timer;
    s16 message_index;

    focused = menu_system.current->focus == menu;
    for (entry_index = 0; menu->data.list.items[entry_index].text != 0; entry_index++) {
        if (focused && menu->data.list.selected == entry_index) {
            menu->data.list.items[entry_index].fade_timer = menu->data.list.items[entry_index].fade_timer + 1;
        } else {
            fade_timer = menu->data.list.items[entry_index].fade_timer;
            if (scale_game_frame_count(menu_fade_duration) < fade_timer) {
                menu->data.list.items[entry_index].fade_timer = scale_game_frame_count(menu_fade_duration);
            }
            menu->data.list.items[entry_index].fade_timer = menu->data.list.items[entry_index].fade_timer > 0
                                                                ? menu->data.list.items[entry_index].fade_timer - 1
                                                                : 0;
        }
    }
    if (!focused) {
        return 0;
    }
    if (g_controller_state.pressed_unmasked & PAD_MENU_CLOSE) {
        if (menu->data.list.flags & LIST_CHOOSES_PLANET) {
            selected_level_index = g_current_level_index;
        }
        return -1;
    }
    if (g_controller_state.pressed_unmasked & PAD_TRIANGLE) {
        if (menu->data.list.flags & LIST_CHOOSES_PLANET) {
            selected_level_index = g_current_level_index;
        }
        if (menu_system.current->back != 0) {
            menu_system.next = menu_system.current->back;
        } else if (menu_system.close_locked == 0) {
            return -1;
        }
    }
    if (g_controller_state.pressed_unmasked & PAD_CROSS) {
        switch (menu->data.list.items[menu->data.list.selected].action) {
            case LIST_DOES_NOTHING:
                break;
            case LIST_OPENS_PAGE:
                menu_system.next = (MenuPage *)menu->data.list.items[menu->data.list.selected].param.value;
                break;
            case LIST_SAVES:
                Moby_PlaySound(0, 17, menu->moby);
                if (mode_freeze_state == CARD_MENU_READY || mode_freeze_state == CARD_MENU_HAS_SAVE) {
                    menu_system.next = (MenuPage *)menu->data.list.items[menu->data.list.selected].param.value;
                    break;
                }
                mode_freeze_flags |= CARD_FLAG_SAVE;
                ((void (*)(int, void *))mode_freeze_init)(
                    3, (void *)(menu->data.list.items[menu->data.list.selected].param.value));
                break;
            case LIST_LOADS:
                Moby_PlaySound(0, 17, menu->moby);
                if (mode_freeze_state == CARD_MENU_READY || mode_freeze_state == CARD_MENU_HAS_SAVE) {
                    menu_system.next = (MenuPage *)menu->data.list.items[menu->data.list.selected].param.value;
                    break;
                }
                mode_freeze_flags |= CARD_FLAG_LOAD;
                ((void (*)(int, void *))mode_freeze_init)(
                    3, (void *)(menu->data.list.items[menu->data.list.selected].param.value));
                break;
            case LIST_PLAYS_SCENE:
                message_index = menu->data.list.items[menu->data.list.selected].param.half.hi;
                if (message_index != 0) {
                    menu_system.scene_moby = menu_action_messages[message_index];
                }
                menu_system.close_request = MENU_CLOSE_SCENE;
                menu_system.return_page = menu_system.current;
                menu_system.return_state = MENU_OPEN;
                menu_system.action_value = menu->data.list.items[menu->data.list.selected].param.half.lo;
                Moby_PlaySound(0, 17, menu->moby);
                return 0;
            case LIST_PLAYS_MOVIE:
                menu_system.return_state = MENU_MAIN;
                menu_system.return_page = menu_system.current;
                menu_system.close_request = MENU_CLOSE_MOVIE;
                menu_system.action_value = menu->data.list.items[menu->data.list.selected].param.value;
                Moby_PlaySound(0, 17, menu->moby);
                return 0;
            case LIST_PLAYS_MOVIE_IN_LANGUAGE:
                menu_system.return_state = MENU_MAIN;
                menu_system.return_page = menu_system.current;
                menu_system.close_request = MENU_CLOSE_MOVIE_IN_LANGUAGE;
                menu_system.action_value = menu->data.list.items[menu->data.list.selected].param.value;
                Moby_PlaySound(0, 17, menu->moby);
                return 0;
            case LIST_PLAYS_MOVIE_LANGUAGE_0:
                menu_system.return_state = MENU_MAIN;
                menu_system.return_page = menu_system.current;
                menu_system.close_request = MENU_CLOSE_MOVIE_LANGUAGE_0;
                menu_system.action_value = menu->data.list.items[menu->data.list.selected].param.value;
                Moby_PlaySound(0, 17, menu->moby);
                return 0;
            case LIST_PLAYS_SLIDESHOW:
                menu_system.return_page = menu_system.current;
                menu_system.return_state = MENU_MAIN;
                menu_system.close_request = MENU_CLOSE_SLIDESHOW;
                Moby_PlaySound(0, 17, menu->moby);
                return 0;
            case LIST_SETS_LANGUAGE:
                g_game_language = menu->data.list.items[menu->data.list.selected].param.value;
                return 0;
            case LIST_REFUSES:
                Moby_PlaySound(2, 17, menu->moby);
                break;
        }
    }
    for (entry_count = 0; menu->data.list.items[entry_count].text != 0; entry_count++) {
    }
    previous_selection = menu->data.list.selected;
    flags = menu->data.list.flags;
    if (flags & LIST_ONLY_BUTTONS) {
        buttons = g_controller_state.raw_pressed;
    } else {
        buttons = g_controller_state.pressed_unmasked;
    }
    if ((buttons & PAD_UP) || ((flags & LIST_L1_R1) && (buttons & PAD_L1))) {
        if (menu->data.list.selected != 0) {
            menu->data.list.selected--;
        } else if (flags & LIST_WRAPS) {
            menu->data.list.selected = entry_count - 1;
        } else {
            menu_system.current->pending_focus = menu->data.list.up;
        }
    }
    if ((buttons & PAD_DOWN) || ((menu->data.list.flags & LIST_L1_R1) && (buttons & PAD_R1))) {
        if (menu->data.list.items[menu->data.list.selected + 1].text != 0 &&
            menu->data.list.items[menu->data.list.selected + 1].action != 0) {
            menu->data.list.selected++;
        } else if (menu->data.list.flags & LIST_WRAPS) {
            menu->data.list.selected = 0;
        } else {
            menu_system.current->pending_focus = menu->data.list.down;
        }
    }
    if (menu->data.list.selected != previous_selection || menu_system.current->pending_focus != 0) {
        Moby_PlaySound(1, 17, menu->moby);
        if (menu->data.list.flags & LIST_CHOOSES_PLANET) {
            selected_level_index = menu_level_indices[menu->data.list.selected];
        }
    }
    return 0;
}
