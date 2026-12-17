/* The JP version. The shared one, in src/game/ui/pause.c, says what it does. */
int draw_prompt_box(char *arg0) {
    char *text;
    int v;

    VU1_addGSregister(GS_REG_ALPHA, GS_BLEND_MIX);
    VU1_addGSregister(GS_REG_TEST, GS_TEST_ALPHA(4) | GS_DEPTH_OFF);
    SetupGifPaging(0);
    text = fallback_prompt_text;
    v = menu_system_save_prompt_kind;
    switch (v) {
        case 0:
        case 1:
        case 2:
            text = msg_string(TEXT_CARD_OVERWRITE);
            break;
        case 3:
            text = msg_string(TEXT_CARD_SAVING);
            break;
    }
    {
        TextBox c = {
            {1, *(int *)(arg0 + 0x24) + 1, 1, *(int *)(arg0 + 0x20) + 1, *(int *)(arg0 + 0x20) >> 1, 5, 0, 0, 16, 5}};

        font_print_window_small(&c, 0x80000000L, text, -1);
        c.s[5] = (*(int *)(arg0 + 0x24) - c.s[7]) >> 1;
        c.s[9] ^= 4;
        font_print_window_small(&c, 0x80000000L, text, -1);
        c.s[0]--;
        c.s[1]--;
        c.s[2]--;
        c.s[3]--;
        c.s[4]--;
        c.s[5]--;
        font_print_window_small(&c, 0x80FFA888L, text, -1);
    }
    DoGifPaging();
    return 2;
}
