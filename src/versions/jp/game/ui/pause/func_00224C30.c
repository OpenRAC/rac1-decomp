/* The JP version. The shared one, in src/game/ui/pause.c, says what it does. */
s32 draw_save_slot_list(MenuScreen *menu) {
    char text[80];
    McSaveSlot *slot;
    s32 color;
    s32 width;
    s32 inner_right;
    s32 highlight_top;
    s32 highlight_bottom;
    s32 inner_top;
    s32 inner_bottom;
    s32 i;
    s32 y;
    s32 play_ticks;
    s32 hours;
    s32 bolts;
    s32 minutes;

    y = 4;
    SetupGifPaging(0);
    for (i = 0; i < MEMORY_CARD_SLOTS; i++) {
        width = menu->width;
        highlight_top = y - 4;
        highlight_bottom = y + 52;
        inner_right = width - 3;
        inner_top = y - 1;
        inner_bottom = y + 49;
        if (memory_card_state.state < 3 && memory_card_state.job < 0 && menu_system.card_idle_frames >= 11 &&
            menu->data.save.slot == i) {
            append_screen_rect_packet(0, highlight_top, width, highlight_bottom, MENU_SELECTED_COLOUR, 0);
            append_screen_rect_packet(3, inner_top, inner_right, inner_bottom, panel_clear_color, 0);
        }
        append_screen_rect_packet(3, inner_top, inner_right, inner_bottom, 0x80303030, 0);
        slot = &memory_card_state.card[0].slots[i];
        if (memory_card_state.state >= 3 || memory_card_state.job >= 0 || menu_system.card_idle_frames < 11 ||
            memory_card_state.card[0].type != 2) {
            y += 48;
        } else {
            if (slot->level == -1) {
                y += 16;
                FontPrintCenterSmall(menu->width / 2, y, MENU_TEXT_COLOUR, msg_string(TEXT_EMPTY), -1);
                y += 32;
            } else {
                play_ticks = slot->time;
                hours = play_ticks / 216000;
                minutes = play_ticks / 3600 - hours * 60;
                color = menu->data.save.slot == i ? (s32)MENU_SELECTED_COLOUR : (s32)MENU_TEXT_COLOUR;
                if (hours > 99) {
                    hours = 99;
                    minutes = 59;
                }
                sprintf(text, fmt_save_play_time, hours, minutes);
                draw_hud_sprite(GetIconFrame(HUD_ICON_MENU_PARTS, 3), 4, y, 16, 16, 128);
                FontPrintSmall(22, y, color, text, -1);
                if (slot->challenge_mode_count != 0) {
                    draw_hud_sprite(GetIconFrame(HUD_ICON_MENU_PARTS, 4), 78, y, 16, 16, 128);
                    sprintf(text, fmt_decimal, slot->challenge_mode_count < 100 ? slot->challenge_mode_count : 99);
                    FontPrintSmall(96, y, color, text, -1);
                }
                bolts = slot->bolts;
                if (bolts > 9999999) {
                    bolts = 9999999;
                }
                y += 16;
                if (bolts < 1000) {
                    sprintf(text, fmt_decimal, bolts);
                } else if (bolts < 1000000) {
                    sprintf(text, fmt_number_thousands, bolts / 1000, bolts % 1000);
                } else {
                    sprintf(text, fmt_save_bolt_count, bolts / 1000000, bolts % 1000000 / 1000, bolts % 1000);
                }
                draw_hud_sprite(GetIconFrame(HUD_ICON_BOLT_SPIN, 15), 4, y, 16, 16, 128);
                FontPrintSmall(22, y, color, text, -1);
                y += 16;
                sprintf(text, fmt_save_date, slot->name.date.b16, slot->name.date.b15, slot->name.date.b17);
                draw_hud_sprite(GetIconFrame(HUD_ICON_MENU_PARTS, 2), 4, y, 16, 16, 128);
                FontPrintSmall(22, y, color, text, -1);
                y += 16;
            }
        }
        if (pal_mode != 0) {
            y += 36;
        } else {
            y += 27;
        }
    }
    DoGifPaging();
    return MENU_DRAW_CORNER;
}
