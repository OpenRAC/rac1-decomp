/* The JP version. The shared one, in src/game/ui/pause.c, says what it does. */
s32 DrawItemsMenu(MenuScreen *menu) {
    char text_buffer[128];
    char *hyphen;
    char *source_end;
    char *destination_end;
    s32 text_length;
    s32 column_divisor;
    s32 x;
    s32 y;
    s32 collected_count;
    if (menu->data.preview.moby != 0) {
        DrawMobyList((int)menu->data.preview.moby, 1);
    }
    SetupGifPaging(0);
    column_divisor = 3;
    {
        /* First measures the text, then draws it with its middle in the middle of the screen. */
        FontWindow text_window;
        FontWindow window_fields;

        libc_memset(&window_fields, 0, sizeof(window_fields));
        window_fields.bottom = *(u16 *)&menu->height;
        window_fields.left = 8;
        window_fields.right = divide_coordinate(menu->width, column_divisor);
        window_fields.line_height = 16;
        window_fields.flags = FONT_WINDOW_CENTER_X | FONT_WINDOW_MEASURE;
        text_window = window_fields;
        text_window.x = add_offset(text_window.left, text_window.right) >> 1;
        libc_strcpy_r(text_buffer, msg_string(TEXT_GOLD_BOLTS));
        /* In language 3 the text has a hyphen, where it may be broken: puts a space after it. */
        if (g_game_language == column_divisor) {
            hyphen = libc_strchr(text_buffer, '-');
            if (hyphen != 0) {
                text_length = libc_strlen(text_buffer);
                source_end = text_buffer + text_length;
                if (hyphen < source_end) {
                    destination_end = source_end;
                    do {
                        destination_end[1] = *source_end;
                        destination_end--;
                        text_length--;
                        source_end = destination_end;
                    } while (hyphen < source_end);
                }
                text_buffer[add_offset(text_length, 1)] = ' ';
            }
        }
        font_print_window_regular(&text_window, 0x8000C0C0L, text_buffer, -1);
        text_window.flags ^= FONT_WINDOW_MEASURE;
        text_window.y = (g_screen_extent.height - text_window.text_height) >> 1;
        font_print_window_regular(&text_window, 0x8000C0C0L, text_buffer, -1);
    }
    x = add_offset(text_shadow_x, 200);
    y = add_offset(text_shadow_y, 29);
    font_print_right_v(x, y, MENU_SHADOW_COLOUR, msg_string(TEXT_BOLTS_FOUND), -1);
    x = add_offset(text_shadow_x, 200);
    y = add_offset(text_shadow_y, 54);
    font_print_right_v(x, y, MENU_SHADOW_COLOUR, msg_string(TEXT_BOLTS_USED), -1);
    x = add_offset(text_shadow_x, 200);
    y = add_offset(text_shadow_y, 84);
    font_print_right_v(x, y, MENU_SHADOW_COLOUR, msg_string(TEXT_BOLTS_REMAIN), -1);
    font_print_right_v(200, 29, MENU_TEXT_COLOUR, msg_string(TEXT_BOLTS_FOUND), -1);
    font_print_right_v(200, 54, MENU_TEXT_COLOUR, msg_string(TEXT_BOLTS_USED), -1);
    font_print_right_v(200, 84, MENU_TEXT_COLOUR, msg_string(TEXT_BOLTS_REMAIN), -1);
    collected_count = count_gold_bolts();
    sprintf(text_buffer, fmt_decimal, collected_count);
    font_print_right_large(add_offset(text_shadow_x, 240), add_offset(text_shadow_y, 29), MENU_SHADOW_COLOUR,
                           text_buffer, -1);
    font_print_right_large(240, 29, MENU_TEXT_COLOUR, text_buffer, -1);
    sprintf(text_buffer, fmt_decimal, count_gold_weapons() * 4);
    font_print_right_large(add_offset(text_shadow_x, 240), add_offset(text_shadow_y, 54), MENU_SHADOW_COLOUR,
                           text_buffer, -1);
    font_print_right_large(240, 54, MENU_TEXT_COLOUR, text_buffer, -1);
    sprintf(text_buffer, fmt_decimal, count_unspent_gold_bolts());
    font_print_right_large(add_offset(text_shadow_x, 240), add_offset(text_shadow_y, 84), MENU_SHADOW_COLOUR,
                           text_buffer, -1);
    font_print_right_large(240, 84, MENU_TEXT_COLOUR, text_buffer, -1);
    append_screen_rect_packet(add_offset(text_shadow_x, 208), add_offset(text_shadow_y, 77),
                              add_offset(text_shadow_x, 242), add_offset(text_shadow_y, 80), MENU_SHADOW_COLOUR, 0);
    append_screen_rect_packet(208, 77, 242, 80, MENU_TEXT_COLOUR, 0);
    DoGifPaging();
    return MENU_DRAW_MIDDLE;
}
