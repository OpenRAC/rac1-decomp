/* The JP version. The shared one, in src/game/ui/pause.c, says what it does. */
int update_menu_choice_list(MenuScreen *screen) {
    MenuSystem *menu = &menu_system;

    if (menu->current->focus != screen) {
        return 0;
    }
    /* KEPT: the pointers in each block, as in update_menu_option_list. */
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
        int before = screen->data.choices.selection;
        if ((pad->pressed_unmasked & PAD_UP) && before != 0) {
            screen->data.choices.selection = before - 1;
        }
        {
            PadState *pad = &g_controller_state;
            if (pad->pressed_unmasked & PAD_DOWN) {
                int selection = screen->data.choices.selection;
                if (screen->data.choices.list[selection + 1].text != 0) {
                    screen->data.choices.selection = selection + 1;
                }
            }
        }
        if (before != screen->data.choices.selection) {
            Moby_PlaySound(1, 17, screen->moby);
        }
    }
    {
        MenuChoice *choice = &screen->data.choices.list[screen->data.choices.selection];
        int count = 0;
        PadState *pad;
        int *option;

        option = choice->option;
        if (option[0] != 0) {
            do {
                count++;
            } while (option[count] != 0 && count < 4);
        }
        pad = &g_controller_state;
        if (pad->pressed_unmasked & (PAD_CROSS | PAD_CIRCLE)) {
            u8 *value = choice->value;
            if (value != 0) {
                *value = (*value + 1) % count;
                Moby_PlaySound(0, 17, screen->moby);
            }
        }
    }
    return 0;
}
