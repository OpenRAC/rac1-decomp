/* The PAL v1.00 version. The shared one, in src/game/ui/pause.c, says what it does. */
int ObtainAllGoldWeaponsMenu(char *arg0) {
    Box18 buf;
    Box18 tmp;
    int x, y;

    libc_memset(&tmp, 0, 24);
    tmp.f2 = *(unsigned short *)(arg0 + 0x24);
    tmp.f6 = *(unsigned short *)(arg0 + 0x20);
    tmp.f10 = 16;
    buf = tmp;
    x = 24;
    y = 4;
    SetupGifPaging(0);
    draw_hud_sprite(GetIconFrame(HUD_ICON_MAP_PARTS, 6), 4, y + 8, 16, 16, 128);
    buf.x = x;
    buf.y = y;
    font_print_window_regular(&buf, 0x80FFA888L, msg_string(TEXT_BUY_GOLD_WEAPONS), -1);
    y = (short)buf.fE + 0x10;
    buf.y = y;
    draw_hud_sprite(GetIconFrame(HUD_ICON_MAP_PARTS, 6), 4, y + 8, 16, 16, 128);
    font_print_window_regular(&buf, 0x80FFA888L, msg_string(TEXT_OBTAIN_ALL_FOR_GOODIES), -1);
    DoGifPaging();
    return 2;
}
