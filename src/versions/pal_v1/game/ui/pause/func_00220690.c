/* The PAL v1.00 version. The shared one, in src/game/ui/pause.c, says what it does. */
int MissionMenu_DrawObjectives(MenuScreen *screen) {
    FontWindow window;
    FontWindow first;
    int done;
    int count;
    int i;
    int y;
    int *choice;
    int *missions;

    y = 24;
    i = 0;
    done = 0;
    SetupGifPaging(0);
    count = collect_mission_ids((void *)SCRATCHPAD, &done, (void *)0, 0);
    VU1_addGSregister(GS_REG_ALPHA, GS_BLEND_MIX);
    VU1_addGSregister(GS_REG_TEST, GS_TEST_ALPHA(16));
    FontPrintLarge(4, 4, MENU_TEXT_COLOUR, msg_string(TEXT_MISSIONS), -1);
    libc_memset(&first, 0, sizeof(first));
    first.bottom = *(unsigned short *)&screen->height;
    first.right = *(unsigned short *)&screen->width;
    first.line_height = 16;
    window = first;
    if (i < count) {
        choice = screen->data.missions.choice;
        missions = (int *)SCRATCHPAD;
        do {
            int chosen = /* KEPT: choice[level]; by its index the sum is the other way round. */
                *(int *)((char *)choice + (level_map_selection.level << 2)) == i;
            int colour = MENU_TEXT_COLOUR;
            int lines;
            int middle = y + 10;
            if (chosen)
                colour = MENU_SELECTED_COLOUR;
            if (chosen)
                disable_font_color_codes();
            window.y = y;
            window.x = 16;
            font_print_window_small(&window, colour, msg_string(*missions), -1);
            if (chosen)
                enable_font_color_codes();
            lines = window.text_height;
            lines = lines / window.line_height;
            missions++;
            draw_menu_selection_marker(9, (lines == 2) ? y + 16 : middle, (done >> i) & 1);
            y += lines * 16;
            i++;
        } while (i < count);
    }
    /* The highest bit is set when all of them are done. */
    if (done < 0) {
        window.flags = FONT_WINDOW_CENTER_X;
        window.y = y + 8;
        window.x = screen->height >> 1;
        font_print_window_small(&window, MENU_SELECTED_COLOUR, msg_string(TEXT_ALL_MISSIONS_COMPLETE), -1);
    }
    DoGifPaging();
    return MENU_DRAW_CORNER;
}
