/* The US version. The shared one, in src/game/ui/pause.c, says what it does. */
int loading_data_menu(MenuScreen *screen) {
    MenuSystem *menu = &menu_system;
    int before = screen->data.save.slot;

    if (menu->card_op_pending != 0) {
        MemoryCardState *card = &memory_card_state;

        if (card->state >= 3) {
            return 0;
        }
        if (card->job >= 0) {
            return 0;
        }
        menu->card_op_pending = 0;
        if (card->error != 0) {
            mode_freeze_flags |= CARD_FLAG_LOAD_FAILED;
            ((void (*)(int, void *))mode_freeze_init)(3, (void *)(menu->current));
            return 0;
        }
        {
            int volume = sound_volume;
            SoundVoices *voices = &voice_pool;

            card->save_requests = 1;
            voices->group_volume[0] = volume * 8 / 10;
            voices->group_volume[1] = music_volume;
            voices->group_volume[2] = volume * 8 / 10;
            voices->group_volume[3] = volume * 7 / 10;
            voices->group_volume[4] = volume * 7 / 10;
            voices->group_volume[5] = volume;
            request_space_load(g_current_level_index);
            screen_globals_base[0] = 0;
        }
    }
    {
        PadState *pad = &g_controller_state;
        if (pad->pressed_unmasked & PAD_MENU_CLOSE) {
            if (menu_system.close_locked == 0) {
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
            pressed = pad->pressed_unmasked;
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
                if (card->card[0].slots[memcard_selected_slot].level >= 0) {
                    MenuSystem *menu;

                    Moby_PlaySound(0, 17, screen->moby);
                    card->chosen_card = 0;
                    card->card[0].save_index = screen->data.save.slot;
                    if (card->job < 0) {
                        card->job_card = 0;
                        card->job = CARD_JOB_LOAD;
                    }
                    menu = &menu_system;
                    menu->card_op_pending = 1;
                    menu->card_op_text = TEXT_CARD_LOADING;
                }
            }
        }
    }
    if (screen->data.save.slot != before) {
        Moby_PlaySound(1, 17, screen->moby);
    }
    return 0;
}
