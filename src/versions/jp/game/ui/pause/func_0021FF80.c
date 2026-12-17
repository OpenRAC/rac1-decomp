/* The JP version. The shared one, in src/game/ui/pause.c, says what it does. */
int DrawGBsShipMenu__maybe(MenuScreen *screen) {
    char text[256];
    CameraSystem *camera = &gCamera;
    Moby *bolt = screen->data.preview.moby;
    int count;

    bolt->pos.x = camera->pos.f[0] + 8.0f;
    bolt->pos.y = camera->pos.f[1] + gold_bolt_marker_y_offset_f;
    bolt->pos.z = camera->pos.f[2] - 0.1f;
    if (screen->data.preview.moby != 0) {
        DrawMobyList((int)screen->data.preview.moby, 1);
    }
    SetupGifPaging(0);
    count = 0;
    {
        int i;
        for (i = 0; i < 4; i++) {
            if (gold_bolts_collected[level_map_selection.level * 4 + i] != 0) {
                count = count + 1;
            }
        }
    }
    sprintf(text, setup_menu_text_format, msg_string(TEXT_BOLTS_FOUND), count, msg_string(TEXT_OF),
            menu_display_value_by_level[level_map_selection.level]);
    font_print_right_c(screen->width - 16, (g_screen_extent.height >> 1) - 8, MENU_SHADOW_COLOUR, text, -1);
    font_print_right_c(screen->width - 17, (g_screen_extent.height >> 1) - 9, MENU_TEXT_COLOUR, text, -1);
    DoGifPaging();
    return MENU_DRAW_MIDDLE;
}
