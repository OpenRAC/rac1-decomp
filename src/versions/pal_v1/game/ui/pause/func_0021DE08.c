/* The PAL v1.00 version. The shared one, in src/game/ui/pause.c, says what it does. */
s32 DrawSoundMenu(SoundMenu_1DE08 *menu) {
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
    slider_padding = center_x + 0x4A;

    font_print_right_r(label_right, row_height - 8, menu->selected_option == 0 ? 0x8020FFFF : 0x80FFA888,
                       msg_string(TEXT_SOUND_VOLUME), -1);
    draw_hud_rect_blended_r(border_left, row_height - 8, menu->width - 0x3F, row_height + 8, 0x80696969, 0);
    draw_hud_rect_blended_r(slider_left, row_height - 6, menu->width - 0x41, row_height + 6, 0x80383838, 0);
    slider_length = (menu->width - slider_padding) * sound_volume_r / 1024;
    draw_hud_sprite_rect(GetIconFrame(HUD_ICON_MENU_PARTS, 8), slider_left << 4, (row_height - 6) << 4,
                         (center_x + 8 + slider_length) << 4, (row_height + 5) << 4, 0, 160, 496, 336, 128);

    second_row = row_height + row_height;
    font_print_right_r(label_right, second_row - 8, menu->selected_option == 1 ? 0x8020FFFF : 0x80FFA888,
                       msg_string(TEXT_MUSIC_VOLUME), -1);
    draw_hud_rect_blended_r(border_left, second_row - 8, menu->width - 0x3F, second_row + 8, 0x80696969, 0);
    draw_hud_rect_blended_r(slider_left, second_row - 6, menu->width - 0x41, second_row + 6, 0x80383838, 0);
    slider_length = (menu->width - slider_padding) * music_volume_r / 1024;
    draw_hud_sprite_rect(GetIconFrame(HUD_ICON_MENU_PARTS, 9), slider_left << 4, (second_row - 6) << 4,
                         (center_x + 8 + slider_length) << 4, (second_row + 5) << 4, 0, 160, 496, 336, 128);

    second_row += row_height;
    font_print_right_r(label_right, second_row - 8, menu->selected_option == 2 ? 0x8020FFFF : 0x80FFA888,
                       msg_string(TEXT_TOGGLE_STEREO), -1);
    FontPrintLarge_r(center_x + 8, second_row - 8, 0x80FFA888,
                     msg_string(playback_mode_r != 0 ? TEXT_STEREO : TEXT_MONO), -1);
    DoGifPaging();
    return 2;
}
