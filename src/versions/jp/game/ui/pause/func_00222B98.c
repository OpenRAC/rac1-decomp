/* The JP version. The shared one, in src/game/ui/pause.c, says what it does. */
int draw_prompt_box(MenuScreen *screen) {
    char *text;

    VU1_addGSregister(GS_REG_ALPHA, GS_BLEND_MIX);
    VU1_addGSregister(GS_REG_TEST, GS_TEST_ALPHA(4) | GS_DEPTH_OFF);
    SetupGifPaging(0);
    text = fallback_prompt_text;
    switch (menu_system.question) {
        case MENU_ASK_OVERWRITE:
        case MENU_ASK_OVERWRITE_AT_END:
        case MENU_ASK_OVERWRITE_FOR_CHALLENGE:
            text = msg_string(TEXT_CARD_OVERWRITE);
            break;
        case MENU_SAYS_SAVING:
            text = msg_string(TEXT_CARD_SAVING);
            break;
    }
    {
        FontWindow window = {1,
                             screen->height + 1,
                             1,
                             screen->width + 1,
                             screen->width >> 1,
                             5,
                             0,
                             0,
                             16,
                             FONT_WINDOW_CENTER_X | FONT_WINDOW_MEASURE};

        font_print_window_small(&window, MENU_SHADOW_COLOUR, text, -1);
        window.y = (screen->height - window.text_height) >> 1;
        window.flags ^= FONT_WINDOW_MEASURE;
        font_print_window_small(&window, MENU_SHADOW_COLOUR, text, -1);
        window.top--;
        window.bottom--;
        window.left--;
        window.right--;
        window.x--;
        window.y--;
        font_print_window_small(&window, MENU_TEXT_COLOUR, text, -1);
    }
    DoGifPaging();
    return MENU_DRAW_CORNER;
}
