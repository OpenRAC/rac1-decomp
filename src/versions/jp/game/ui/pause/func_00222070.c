/* The JP version. The shared one, in src/game/ui/pause.c, says what it does. */
s32 DrawCheatsMenu(MenuScreen *menu) {
    FontWindow window;
    FontWindow first_window;
    MenuOption *entry;
    s32 entry_count;
    s32 entry_index;
    s32 draw_index;
    s32 draw_y;
    s32 line_spacing;
    s32 color;
    s32 enabled;

    VU1_addGSregister(GS_REG_TEST, GS_TEST_ALPHA(4) | GS_DEPTH_OFF);
    SetupGifPaging(0);
    if ((menu->data.options.flags & 1) && menu->data.options.list->text == 0) {
        libc_memset(&first_window, 0, sizeof(first_window));
        first_window.bottom = menu->height + 1;
        first_window.right = menu->width + 1;
        first_window.x = menu->width >> 1;
        first_window.top = 1;
        first_window.left = 1;
        first_window.y = menu->height / 3;
        first_window.line_height = 16;
        first_window.flags = FONT_WINDOW_CENTER_X;

        window = first_window;
        font_print_window_regular(&window, MENU_TEXT_COLOUR, msg_string(TEXT_NO_CHEATS), -1);
    }
    entry_count = 0;
    while (menu->data.options.list[entry_count].text != 0) {
        entry_count++;
    }
    line_spacing = menu->height / (entry_count + 1);
    draw_y = menu->height / (entry_count + 1) - 8;
    entry_index = 0;
    draw_index = 0;
    if (menu->data.options.list[0].text != 0) {
        do {
            entry = &menu->data.options.list[draw_index];
            color = entry_index == menu->data.options.selection ? MENU_SELECTED_COLOUR : MENU_TEXT_COLOUR;
            enabled = 0;
            if (entry->flag != 0) {
                enabled = *entry->flag;
            }
            FontPrintLarge(12, draw_y, color, msg_string(entry->text), -1);
            font_print_right_v(menu->width - 12, draw_y, MENU_TEXT_COLOUR,
                               msg_string(enabled ? entry->on_text : entry->off_text), -1);
            draw_y += line_spacing;
            draw_index++;
            entry_index++;
        } while (menu->data.options.list[entry_index].text != 0);
    }
    DoGifPaging();
    return MENU_DRAW_CORNER;
}
