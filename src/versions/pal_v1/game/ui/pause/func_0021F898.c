/* The PAL v1.00 version. The shared one, in src/game/ui/pause.c, says what it does. */
int DrawQuitGameMenu(MenuScreen *screen) {
    FontWindow window;
    int width = screen->width;
    int height = screen->height;
    int middle;
    int title_y, no_y, yes_y;
    int answer_width, yes_width, x;

    libc_memset(&window, 0, sizeof(window));
    middle = width / 2;
    title_y = height - 64;
    no_y = height - 40;
    yes_y = height - 20;
    window.left = 4;
    window.right = width - 4;
    window.x = middle;
    window.y = 6;
    window.text_width = width;
    window.text_height = height;
    window.line_height = 16;
    window.flags = FONT_WINDOW_CENTER_X;
    window.bottom = height;
    SetupGifPaging(0);
    VU1_addGSregister(GS_REG_TEST, GS_TEST_ALPHA(4) | GS_DEPTH_OFF);
    font_print_window_regular(&window, MENU_TEXT_COLOUR, msg_string(TEXT_CONFIRM_QUIT_GAME), -1);
    FontPrintCenter(middle, title_y, MENU_TEXT_COLOUR, msg_string(TEXT_QUIT_GAME), -1);
    answer_width = measure_text_width_regular(msg_string(TEXT_NO_TRIANGLE), -1);
    yes_width = measure_text_width_regular(msg_string(TEXT_YES_CIRCLE), -1);
    if (yes_width >= answer_width) {
        answer_width = yes_width;
    }
    x = (screen->width - answer_width) >> 1;
    FontPrintLarge(x, no_y, MENU_TEXT_COLOUR, msg_string(TEXT_NO_TRIANGLE), -1);
    FontPrintLarge(x, yes_y, MENU_TEXT_COLOUR, msg_string(TEXT_YES_CIRCLE), -1);
    DoGifPaging();
    return MENU_DRAW_CORNER;
}
