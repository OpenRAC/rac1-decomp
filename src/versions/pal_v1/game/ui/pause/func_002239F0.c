/* The PAL v1.00 version. The shared one, in src/game/ui/pause.c, says what it does. */
int ObtainAllGoldWeaponsMenu(MenuScreen *screen) {
    FontWindow window;
    FontWindow first;
    int x, y;

    libc_memset(&first, 0, sizeof(first));
    first.bottom = *(unsigned short *)&screen->height;
    first.right = *(unsigned short *)&screen->width;
    first.line_height = 16;
    window = first;
    x = 24;
    y = 4;
    SetupGifPaging(0);
    draw_hud_sprite(GetIconFrame(HUD_ICON_MAP_PARTS, 6), 4, y + 8, 16, 16, 128);
    window.x = x;
    window.y = y;
    font_print_window_regular(&window, MENU_TEXT_COLOUR, msg_string(TEXT_BUY_GOLD_WEAPONS), -1);
    y = window.text_height + 16;
    window.y = y;
    draw_hud_sprite(GetIconFrame(HUD_ICON_MAP_PARTS, 6), 4, y + 8, 16, 16, 128);
    font_print_window_regular(&window, MENU_TEXT_COLOUR, msg_string(TEXT_OBTAIN_ALL_FOR_GOODIES), -1);
    DoGifPaging();
    return MENU_DRAW_CORNER;
}
