/* The PAL v1.00 version. The shared one, in src/game/ui/pause.c, says what it does. */
s32 DrawSoundMenu(MenuScreen *menu) {
    s32 center_x;
    s32 row_height;
    s32 label_right;
    s32 border_left;
    s32 slider_left;
    s32 slider_padding;
    s32 slider_length;
    s32 second_row;

    row_height = menu->height >> 2;
    center_x = menu->width >> 1;
    SetupGifPaging(0);
    label_right = center_x - 8;
    border_left = center_x + 7;
    slider_left = center_x + 9;
    slider_padding = center_x + 74;

    font_print_right_r(label_right, row_height - 8,
                       menu->data.list.selected == 0 ? MENU_SELECTED_COLOUR : MENU_TEXT_COLOUR,
                       msg_string(TEXT_SOUND_VOLUME), -1);
    append_screen_rect_packet(border_left, row_height - 8, menu->width - 63, row_height + 8, 0x80696969, 0);
    append_screen_rect_packet(slider_left, row_height - 6, menu->width - 65, row_height + 6, 0x80383838, 0);
    slider_length = (menu->width - slider_padding) * sound_volume / 1024;
    draw_hud_sprite_rect(GetIconFrame(HUD_ICON_MENU_PARTS, 8), slider_left << 4, (row_height - 6) << 4,
                         (center_x + 8 + slider_length) << 4, (row_height + 5) << 4, 0, 160, 496, 336, 128);

    second_row = row_height + row_height;
    font_print_right_r(label_right, second_row - 8,
                       menu->data.list.selected == 1 ? MENU_SELECTED_COLOUR : MENU_TEXT_COLOUR,
                       msg_string(TEXT_MUSIC_VOLUME), -1);
    append_screen_rect_packet(border_left, second_row - 8, menu->width - 63, second_row + 8, 0x80696969, 0);
    append_screen_rect_packet(slider_left, second_row - 6, menu->width - 65, second_row + 6, 0x80383838, 0);
    slider_length = (menu->width - slider_padding) * music_volume / 1024;
    draw_hud_sprite_rect(GetIconFrame(HUD_ICON_MENU_PARTS, 9), slider_left << 4, (second_row - 6) << 4,
                         (center_x + 8 + slider_length) << 4, (second_row + 5) << 4, 0, 160, 496, 336, 128);

    second_row += row_height;
    font_print_right_r(label_right, second_row - 8,
                       menu->data.list.selected == 2 ? MENU_SELECTED_COLOUR : MENU_TEXT_COLOUR,
                       msg_string(TEXT_TOGGLE_STEREO), -1);
    FontPrintLarge(center_x + 8, second_row - 8, MENU_TEXT_COLOUR,
                   msg_string(playback_mode != 0 ? TEXT_STEREO : TEXT_MONO), -1);
    DoGifPaging();
    return 2;
}
