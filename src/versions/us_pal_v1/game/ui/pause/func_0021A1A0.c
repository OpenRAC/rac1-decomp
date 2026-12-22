/* The PAL v1.00 version. The shared one, in src/game/ui/pause.c, says what it does. */
void update_title_menu(void) {
    s32 i;
    s32 j;
    s32 k;
    s32 turn_back;
    MenuScreen *screen;
    MenuScreen **screens;
    MenuScreen *focus;

    menu_system.update_count = menu_system.update_count + 1;
    reset_active_camera_position_and_basis();
    if (menu_system.state == MENU_CLOSING) {
        if (menu_system.timer != 0) {
            menu_system.timer = menu_system.timer - 1;
            if (menu_system.timer != 0) {
                return;
            }
        }
        if (cd_read_active[0] != 0) {
            return;
        }
        vu1_chain_reserved_bytes = 0x1E000;
        select_level_vu_chain();
        UpdateFog();
        space_load_in_progress = 1;
        menu_system.help_text_buffer = 0;
        menu_system.picture_buffer = 0;
        menu_system.memory = 0;
        menu_system.background = 0;
        g_game_mode = GAME_MODE_PLAY;
        return;
    }
    if (menu_system.state == MENU_OPEN || menu_system.state == MENU_OPEN_TITLE) {
        initialize_title_menu();
    }
    if (mode_freeze_flags & CARD_FLAG_REMOVED) {
        ((void (*)(int, void *))mode_freeze_init)(3, (void *)(menu_system.current));
        return;
    }
    if (menu_system.state == MENU_SWITCHING) {
        menu_system.timer = (menu_system.timer < 1) ? 0 : menu_system.timer - 1;
        if (menu_system.timer == 0) {
            MenuPage *next = menu_system.next;
            menu_system.next = 0;
            menu_system.current = next;
            menu_system.state = next->state;
            for (i = 0; i < MENU_PANELS; i++) {
                screen = menu_system.current->screens[i];
                if (screen != 0 && screen->enter != 0) {
                    screen->enter(screen, 0);
                }
            }
        }
    } else if (menu_system.next != 0) {
        if (menu_system.current == menu_system.next) {
            Moby_PlaySound(3, 17, panel_slots[0]);
        } else {
            Moby_PlaySound(4, 17, panel_slots[0]);
        }
        for (i = 0; i < MENU_PANELS; i++) {
            screen = menu_system.current->screens[i];
            if (screen != 0 && screen->leave != 0) {
                screen->leave(screen, 0);
            }
        }
        turn_back = (menu_system.next == menu_system.current->back);
        if (menu_system.current == menu_system.next) {
            turn_back = turn_back ^ 1;
        }
        for (j = 0; j < MENU_PANELS; j++) {
            if (menu_system.next->screens[j] != 0) {
                menu_system.next->screens[j]->moby = (s32)panel_slots[j];
            }
            if (turn_back) {
                s32 anim = menu_system.current->moby_anims[j];
                MobySetAnimation(panel_slots[j], anim, panel_slots[j]->pclass->seqs[anim]->nframes - 1);
                panel_slots[j]->anim_speed = -1.0f;
            } else {
                MobySetAnimation(panel_slots[j], menu_system.next->moby_anims[j], 0);
                panel_slots[j]->anim_speed = 1.0f;
            }
        }
        menu_system.state = MENU_SWITCHING;
        menu_system.timer = 12;
        menu_system.previous = menu_system.current;
        menu_system.current = 0;
    }
    if (menu_system.current != 0) {
        screens = menu_system.current->screens;
        for (k = 0; k < MENU_PANELS; k++) {
            if (screens != 0 && screens[k] != 0 && screens[k]->update != 0) {
                if (screens[k]->update(screens[k]) != 0) {
                    menu_system.close_request = MENU_CLOSE;
                }
            }
        }
        if (menu_system.current != 0 && menu_system.current->pending_focus != 0) {
            focus = menu_system.current->focus;
            if (focus->leave != 0) {
                focus->leave(focus, 1);
            }
            menu_system.current->focus = menu_system.current->pending_focus;
            menu_system.current->pending_focus = 0;
            focus = menu_system.current->focus;
            if (focus->enter != 0) {
                focus->enter(focus, 1);
            }
        }
    }
    update_visible_resident_objects();
    if (menu_system.close_request != MENU_STAYS_OPEN) {
        close_menu_system();
    }
}
