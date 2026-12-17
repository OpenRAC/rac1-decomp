/* The JP version. The shared one, in src/game/ui/pause.c, says what it does. */
s32 DrawItemsMenu(ItemsMenu *menu) {
    char text_buffer[128];
    char *hyphen;
    char *source_end;
    char *destination_end;
    char *format;
    s32 text_length;
    s32 column_divisor;
    s32 x;
    s32 y;
    s32 collected_count;
    if (menu->help_tip != 0) {
        DrawMobyList(menu->help_tip, 1);
    }
    SetupGifPaging(0);
    column_divisor = 3;
    {
        /* Retail clears the 24-byte text window, fills the height, left (8), signed
           width / 3, line advance 0x10 and flags 5, copies it, then centres the anchor. */
        struct TextRegion text_window;
        struct TextRegion window_fields;

        libc_memset_r(&window_fields, 0, sizeof(window_fields));
        window_fields.bottom = menu->height;
        window_fields.left = 8;
        window_fields.right = divide_coordinate(menu->width, column_divisor);
        window_fields.line_advance = 16;
        window_fields.flags = 5;
        text_window = window_fields;
        text_window.anchor_x = add_offset(text_window.left, text_window.right) >> 1;
        libc_strcpy_r(text_buffer, msg_string_r3(TEXT_GOLD_BOLTS));
        if (g_game_language_r2[0] == column_divisor) {
            hyphen = libc_strchr(text_buffer, 45);
            if (hyphen != 0) {
                text_length = libc_strlen_r(text_buffer);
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
                text_buffer[add_offset(text_length, 1)] = 32;
            }
        }
        font_print_window_regular_r(&text_window, 0x8000C0C0L, text_buffer, -1);
        text_window.flags ^= 4;
        text_window.anchor_y = (g_screen_extent_r.height - text_window.rendered_height) >> 1;
        font_print_window_regular_r(&text_window, 0x8000C0C0L, text_buffer, -1);
    }
    x = add_offset((*(s32 *)&text_shadow_x), 200);
    y = add_offset((*(s32 *)&text_shadow_y), 29);
    font_print_right_v(x, y, 0x80000000L, msg_string_r3(TEXT_BOLTS_FOUND), -1);
    x = add_offset((*(s32 *)&text_shadow_x), 200);
    y = add_offset((*(s32 *)&text_shadow_y), 54);
    font_print_right_v(x, y, 0x80000000L, msg_string_r3(TEXT_BOLTS_USED), -1);
    x = add_offset((*(s32 *)&text_shadow_x), 200);
    y = add_offset((*(s32 *)&text_shadow_y), 84);
    font_print_right_v(x, y, 0x80000000L, msg_string_r3(TEXT_BOLTS_REMAIN), -1);
    font_print_right_v(200, 29, 0x80FFA888L, msg_string_r3(TEXT_BOLTS_FOUND), -1);
    font_print_right_v(200, 54, 0x80FFA888L, msg_string_r3(TEXT_BOLTS_USED), -1);
    font_print_right_v(200, 84, 0x80FFA888L, msg_string_r3(TEXT_BOLTS_REMAIN), -1);
    collected_count = count_gold_bolts();
    sprintf(text_buffer, fmt_decimal, collected_count);
    font_print_right_large(add_offset((*(s32 *)&text_shadow_x), 240), add_offset((*(s32 *)&text_shadow_y), 29),
                           0x80000000L, text_buffer, -1);
    font_print_right_large(240, 29, 0x80FFA888L, text_buffer, -1);
    sprintf(text_buffer, fmt_decimal, count_gold_weapons() * 4);
    font_print_right_large(add_offset((*(s32 *)&text_shadow_x), 240), add_offset((*(s32 *)&text_shadow_y), 54),
                           0x80000000L, text_buffer, -1);
    font_print_right_large(240, 54, 0x80FFA888L, text_buffer, -1);
    sprintf(text_buffer, fmt_decimal, count_unspent_gold_bolts());
    font_print_right_large(add_offset((*(s32 *)&text_shadow_x), 240), add_offset((*(s32 *)&text_shadow_y), 84),
                           0x80000000L, text_buffer, -1);
    font_print_right_large(240, 84, 0x80FFA888L, text_buffer, -1);
    draw_hud_rect_blended_r3(add_offset((*(s32 *)&text_shadow_x), 208), add_offset((*(s32 *)&text_shadow_y), 77),
                             add_offset((*(s32 *)&text_shadow_x), 242), add_offset((*(s32 *)&text_shadow_y), 80),
                             0x80000000L, 0);
    draw_hud_rect_blended_r3(208, 77, 242, 80, 0x80FFA888L, 0);
    DoGifPaging();
    return 8;
}
