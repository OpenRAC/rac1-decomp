/* The US and PAL v1.00 version. The shared one, in src/game/ui/pause.c, says what it does. */
int saving_data_menu(MenuScreen *screen) {
    MenuSystem *menu = &menu_system;
    int step;
    int before;

    if (menu->current->focus != screen) {
        return 0;
    }
    if (screen->data.save.step == SAVE_IDLE) {
        MenuPage *previous = menu->previous;
        if (previous == &save_overwrite_confirm_page) {
            if (previous->confirmed != 0) {
                screen->data.save.step = SAVE_START;
            }
        }
    }
    step = screen->data.save.step;
    if (step == SAVE_START) {
        MenuSystem *menu;

        prepare_save_game(screen->data.save.save_data, screen->data.save.slot);
        menu = &menu_system;
        menu->card_op_pending = step;
        menu->card_op_text = TEXT_CARD_SAVING;
    }
    screen->data.save.step = SAVE_STARTED;
    before = screen->data.save.slot;
    {
        MenuSystem *menu = &menu_system;

        if (menu->card_op_pending != 0) {
            char *dates;
            MemoryCardState *card = &memory_card_state;

            if (card->state >= 3) {
                return 0;
            }
            if (card->job >= 0) {
                return 0;
            }
            menu->card_op_pending = 0;
            if (card->error != 0) {
                mode_freeze_flags |= CARD_FLAG_SAVE_FAILED;
                ((void (*)(int, void *))mode_freeze_init)(3, (void *)(menu->current));
                return 0;
            }
            dates = (char *)&card->card[0].slots[0].name; /* KEPT: the first date; with the index the sum is another. */
            card->card[0].slots[card->card[0].save_index].bolts = gBolts;
            card->card[0].slots[card->card[0].save_index].level = g_current_level_index;
            card->card[0].slots[card->card[0].save_index].time = game_clock_ticks;
            *(SaveDate *)(dates + card->card[0].save_index * sizeof(McSaveSlot)) = save_clock_time_s;
            card->card[0].slots[card->card[0].save_index].challenge_mode_count = challenge_mode_count;
        }
    }
    {
        PadState *pad = &g_controller_state;
        if (pad->pressed_unmasked & PAD_MENU_CLOSE) {
            MenuSystem *menu = &menu_system;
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
            } else if (menu->close_locked == 0) {
                return -1;
            }
        }
    }
    if (mode_freeze_state != CARD_MENU_HAS_SAVE && mode_freeze_state != CARD_MENU_READY) {
        MenuSystem *menu = &menu_system;
        menu->next = menu->current->back;
        return 0;
    }
    {
        MemoryCardState *card = &memory_card_state;
        int pressed;
        int slot;

        if (card->state >= 3) {
            return 0;
        }
        if (card->job >= 0) {
            return 0;
        }
        {
            MenuSystem *menu = &menu_system;
        }
        if (card->card[0].type != 2) {
            return 0;
        }
        if (screen->data.save.flags & SAVE_ONLY_BUTTONS) {
            PadState *pad = &g_controller_state;
            pressed = pad->raw_pressed;
        } else {
            PadState *pad = &g_controller_state;
            pressed = pad->pressed;
        }
        slot = memcard_selected_slot;
        screen->data.save.slot = slot;
        if ((pressed & PAD_UP) && slot != 0) {
            screen->data.save.slot = slot - 1;
        }
        if ((pressed & PAD_DOWN) && screen->data.save.slot < MEMORY_CARD_SLOTS - 1) {
            screen->data.save.slot = screen->data.save.slot + 1;
        }
        memcard_selected_slot = screen->data.save.slot;
        if (pressed & PAD_CROSS) {
            MemoryCardState *card = &memory_card_state;

            if (card->card[0].type == 2) {
                if (card->card[0].slots[memcard_selected_slot].level != -1) {
                    MenuSystem *menu = &menu_system;

                    menu->question = MENU_ASK_OVERWRITE;
                    menu->next = &save_overwrite_confirm_page;
                    save_confirm_slot = screen->data.save.slot;
                } else {
                    screen->data.save.step = SAVE_START;
                }
            }
        }
    }
    if (screen->data.save.slot != before) {
        Moby_PlaySound(1, 17, screen->moby);
    }
    return 0;
}
