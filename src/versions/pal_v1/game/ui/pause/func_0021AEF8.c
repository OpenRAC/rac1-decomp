/* The PAL v1.00 version. The shared one, in src/game/ui/pause.c, says what it does. */
int draw_menu_icon_list(MenuScreen *screen) {
    int x = (screen->width * 16 - 512) >> 1;
    int y = screen->data.icons.first_y;
    int top = y;
    int i;

    SetupGifPaging(0);
    for (i = 0; i < screen->data.icons.count; i++) {
        struct MenuIconRow *row = &screen->data.icons.list[i];

        if (screen->data.icons.cursor == i) {
            append_screen_rect_packet(
                x - 48, y - 48, x + 560, y + 560,
                (unsigned int)((subtract_integer_with_clamp((game_frame_counter & 63) - 32) + 64) * 0x10202 |
                               0x80000000),
                1);
            append_screen_rect_packet(x - 16, y - 16, x + 528, y + 528, panel_clear_color, 1);
        }
        draw_hud_sprite_subpixel(GetIconFrame(row->icon, row->frame), x, y, 512, 512, 128);
        y += ICON_ROW_HEIGHT;
    }
    if (top < 0) {
        append_screen_rect_packet(0, 0, screen->width, 20, panel_clear_color, 0);
        draw_hud_sprite(GetIconFrame(HUD_ICON_MENU_PARTS, 6), x >> 4, 2, 32, 16, 128);
    }
    if (screen->height * 16 < y) {
        append_screen_rect_packet(0, screen->height - 20, screen->width, screen->height, panel_clear_color, 0);
        draw_hud_sprite_flipped(GetIconFrame(HUD_ICON_MENU_PARTS, 6), x >> 4, screen->height - 18, 32, 16, 128);
    }
    DoGifPaging();
    return 2;
}
