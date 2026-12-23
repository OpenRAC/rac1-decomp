/* MenuSystem.close_locked, at its address in each of the two versions */
#if defined(VERSION_US)
extern int menu_close_locked __asm__("D_U_001D5D14");
#else
extern int menu_close_locked __asm__("D_E1_001D5C94");
#endif
/* The US and PAL v1.00 version. The shared one, in src/game/ui/pause.c, says what it does. */
int update_menu_icon_list(MenuScreen *screen) {
    if ((g_controller_state.pressed_unmasked & PAD_MENU_CLOSE) && menu_close_locked == 0) {
        return 1;
    }
    if (g_controller_state.pressed_unmasked & PAD_TRIANGLE) {
        MenuSystem *menu = &menu_system;
        MenuPage *back = menu->current->back;
        if (back != 0) {
            menu->next = back;
        } else if (menu->close_locked == 0) {
            return -1;
        }
    }
    {
        PadState *pad = &g_controller_state;
        int pressed = pad->pressed_unmasked;
        int old = screen->data.icons.cursor;
        if ((pressed & PAD_UP) && old != 0) {
            screen->data.icons.cursor = old - 1;
        }
        if (pressed & PAD_DOWN) {
            int next = screen->data.icons.cursor + 1;
            if (next < screen->data.icons.count) {
                screen->data.icons.cursor = next;
            }
        }
        if (screen->data.icons.cursor != old) {
            Moby_PlaySound(MENU_SOUND_MOVE, MENU_SOUND_FLAGS, screen->moby);
        }
    }
    {
        int height = screen->height * 16;
        if (height / ICON_ROW_HEIGHT >= screen->data.icons.count) {
            screen->data.icons.first_y = 96; /* later ICONS_TOP */
        } else {
            int rows = (height - 40) / ICON_ROW_HEIGHT;
            int before_last;
            if (screen->data.icons.first_row >= screen->data.icons.cursor) {
                screen->data.icons.first_row = screen->data.icons.cursor - 1;
                if (screen->data.icons.first_row < 0) {
                    screen->data.icons.first_row = 0;
                }
            }
            before_last = rows - 2;
            if (screen->data.icons.first_row < screen->data.icons.cursor - before_last) {
                screen->data.icons.first_row = screen->data.icons.cursor - before_last;
            }
            screen->data.icons.first_y = 400 - screen->data.icons.first_row * ICON_ROW_HEIGHT;
        }
    }
    return 0;
}
