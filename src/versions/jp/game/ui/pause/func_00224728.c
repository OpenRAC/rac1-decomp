/* The JP version. The shared one, in src/game/ui/pause.c, says what it does. */
s32 saving_data_menu2(MenuScreen *screen) {
    s32 before;
    s32 pressed;
    s32 cursor;
    s32 slot;
    s32 flags;
    MenuPage *back;

    if (menu_system.current->focus != screen) {
        return 0;
    }
    before = screen->data.save.slot;
    if (screen->data.save.step == SAVE_IDLE && menu_system.previous == &save_menu_overwrite_confirm_page &&
        menu_system.previous->confirmed != 0) {
        screen->data.save.step = SAVE_START;
    }
    if (screen->data.save.step == SAVE_IDLE && menu_system.previous == &save_menu_load_confirm_page &&
        menu_system.previous->confirmed != 0) {
        screen->data.save.step = SAVE_START;
    }
    if (screen->data.save.step == SAVE_START) {
        if (screen->data.save.flags & SAVE_FOR_CHALLENGE) {
            load_level_zero_preserving_progress(screen->data.save.slot);
        } else {
            start_memory_card_save(screen->data.save.save_data, screen->data.save.slot);
        }
        menu_system.card_op_pending = 1;
        menu_system.card_op_text = TEXT_CARD_SAVING;
        memory_card_error_latch = 0;
    }
    screen->data.save.step = SAVE_STARTED;

    if (menu_system.card_op_pending != 0) {
        if (memory_card_state.state >= 3 || memory_card_state.job >= 0 || menu_system.card_idle_frames < 11) {
            return 0;
        }
        menu_system.card_op_pending = 0;
        if (memory_card_state.error != 0 || memory_card_state.card[0].result != 0 || memory_card_error_latch != 0) {
            if (pause_restart_reset_flag != 0) {
                mode_freeze_flags |= CARD_FLAG_SAVE_FAILED;
                mode_freeze_init(FREEZE_SAVE_FAILED, menu_system.current, memory_card_state.save_requests);
                memory_card_state.save_requests = 0;
                return 0;
            } else {
                mode_freeze_flags |= CARD_FLAG_SAVE_FAILED;
                memory_card_state.save_requests = 0;
                mode_freeze_init(FREEZE_CARD, menu_system.current, 0);
                return 0;
            }
        }
        memory_card_state.save_requests = 1;
        memory_card_state.card[0].slots[memory_card_state.card[0].save_index].bolts = gBolts;
        memory_card_state.card[0].slots[memory_card_state.card[0].save_index].level = g_current_level_index;
        memory_card_state.card[0].slots[memory_card_state.card[0].save_index].time = game_clock_ticks;
        *(SaveDate *)&memory_card_state.card[0].slots[memory_card_state.card[0].save_index].name = save_clock_time_s;
        memory_card_state.card[0].slots[memory_card_state.card[0].save_index].challenge_mode_count =
            challenge_mode_count;
        request_space_load(0);
        screen_globals_base[0] = 1;
        return 0;
    }

    if ((g_controller_state.pressed_unmasked & PAD_MENU_CLOSE) && menu_system.close_locked == 0) {
        return 1;
    }
    if (g_controller_state.pressed_unmasked & PAD_TRIANGLE) {
        back = menu_system.current->back;
        if (back != 0) {
            menu_system.next = back;
            return 0;
        } else if (menu_system.close_locked == 0) {
            return -1;
        }
    }
    if (mode_freeze_state != CARD_MENU_HAS_SAVE && mode_freeze_state != CARD_MENU_READY) {
        menu_system.next = menu_system.current->back;
        return 0;
    }
    if (memory_card_state.state >= 3 || memory_card_state.job >= 0 || menu_system.card_idle_frames < 11 ||
        memory_card_state.card[0].type != 2) {
        return 0;
    }

    if (screen->data.save.flags & SAVE_REPEATS) {
        pressed = g_controller_state.raw_pressed;
    } else {
        pressed = g_controller_state.pressed;
    }
    screen->data.save.slot = memcard_selected_slot;
    if ((pressed & PAD_UP) && memcard_selected_slot != 0) {
        screen->data.save.slot = memcard_selected_slot - 1;
    }
    if (pressed & PAD_DOWN) {
        slot = screen->data.save.slot;
        if (slot < MEMORY_CARD_SLOTS - 1) {
            screen->data.save.slot = slot + 1;
        }
    }
    cursor = screen->data.save.slot;
    memcard_selected_slot = cursor;
    if ((pressed & PAD_CIRCLE) && memory_card_state.card[0].type == 2) {
        if (memory_card_state.card[0].slots[cursor].level != -1) {
            menu_system.next = (screen->data.save.flags & SAVE_FOR_CHALLENGE) ? &save_menu_load_confirm_page
                                                                              : &save_menu_overwrite_confirm_page;
            menu_system.question = (screen->data.save.flags & SAVE_FOR_CHALLENGE) ? MENU_ASK_OVERWRITE_FOR_CHALLENGE
                                                                                  : MENU_ASK_OVERWRITE_AT_END;
            save_confirm_slot = screen->data.save.slot;
        } else {
            screen->data.save.step = SAVE_START;
        }
    } else if (pressed & PAD_CROSS) {
        if (screen->data.save.flags & SAVE_FOR_CHALLENGE) {
            if (memory_card_state.save_requests != 0) {
                mode_freeze_init(FREEZE_CARD_REMOVED, 0, 0);
                goto sound;
            }
            memory_card_state.save_requests = 0;
            load_level_zero_preserving_progress(-1);
        } else {
            goto no_save;
        }
    load:
        request_space_load(0);
        screen_globals_base[0] = 1;
        return 0;
    no_save:
        memory_card_state.save_requests = 0;
        flags = mode_freeze_flags & ~CARD_FLAG_SAVE;
        mode_freeze_flags = flags & ~CARD_FLAG_LOAD;
        load_and_initialize_level_chunk();
        goto load;
    }
sound:
    if (screen->data.save.slot != before) {
        Moby_PlaySound(1, 17, screen->moby);
    }
    return 0;
}
