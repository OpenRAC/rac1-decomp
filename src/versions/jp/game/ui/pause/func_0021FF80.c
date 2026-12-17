/* The JP version. The shared one, in src/game/ui/pause.c, says what it does. */
int DrawGBsShipMenu__maybe(char *arg0) {
    char buf[256];
    char *t = gCamera;
    char *o = *(char **)(arg0 + 0x44);
    int count;

    *(float *)(o + 0x10) = *(float *)(t + 0x140) + 8.0f;
    *(float *)(o + 0x14) = *(float *)(t + 0x144) + gold_bolt_marker_y_offset_f;
    *(float *)(o + 0x18) = *(float *)(t + 0x148) - 0.1f;
    if (*(int *)(arg0 + 0x44) != 0) {
        DrawMobyList(*(int *)(arg0 + 0x44), 1);
    }
    SetupGifPaging(0);
    count = 0;
    {
        int k;
        for (k = 0; k < 4; k++) {
            if (gold_bolts_collected[level_map_selection.level * 4 + k] != 0) {
                count = count + 1;
            }
        }
    }
    sprintf(buf, setup_menu_text_format, msg_string(TEXT_BOLTS_FOUND), count, msg_string(TEXT_OF),
            menu_display_value_by_level[level_map_selection.level]);
    font_print_right_c(*(int *)(arg0 + 0x20) - 0x10, (g_screen_extent[1] >> 1) - 8, 0x80000000L, buf, -1);
    font_print_right_c(*(int *)(arg0 + 0x20) - 0x11, (g_screen_extent[1] >> 1) - 9, 0x80FFA888L, buf, -1);
    DoGifPaging();
    return 8;
}
