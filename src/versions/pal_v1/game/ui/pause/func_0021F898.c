/* The PAL v1.00 version. The shared one, in src/game/ui/pause.c, says what it does. */
int DrawQuitGameMenu(char *arg0) {
    short box[12];
    int w = *(int *)(arg0 + 0x20);
    int h = *(int *)(arg0 + 0x24);
    int cx;
    int y1, y2, y3;
    int a, b, x;

    libc_memset(box, 0, 24);
    cx = w / 2;
    y1 = h - 0x40;
    y2 = h - 0x28;
    y3 = h - 0x14;
    box[2] = 4;
    box[3] = w - 4;
    box[4] = cx;
    box[5] = 6;
    box[6] = w;
    box[7] = h;
    box[8] = 16;
    box[9] = 1;
    box[1] = h;
    SetupGifPaging(0);
    VU1_addGSregister(GS_REG_TEST, GS_TEST_ALPHA(4) | GS_DEPTH_OFF);
    font_print_window_regular(box, 0x80FFA888L, msg_string(TEXT_CONFIRM_QUIT_GAME), -1);
    FontPrintCenter(cx, y1, 0x80FFA888L, msg_string(TEXT_QUIT_GAME), -1);
    a = measure_text_width_regular(msg_string(TEXT_NO_TRIANGLE), -1);
    b = measure_text_width_regular(msg_string(TEXT_YES_CIRCLE), -1);
    if (b >= a) {
        a = b;
    }
    x = (*(int *)(arg0 + 0x20) - a) >> 1;
    FontPrintLarge(x, y2, 0x80FFA888L, msg_string(TEXT_NO_TRIANGLE), -1);
    FontPrintLarge(x, y3, 0x80FFA888L, msg_string(TEXT_YES_CIRCLE), -1);
    DoGifPaging();
    return 2;
}
