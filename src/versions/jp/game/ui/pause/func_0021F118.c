/* The JP version. The shared one, in src/game/ui/pause.c, says what it does. */
int draw_item_preview_screen(MenuScreen *screen) {
    short window[10]; /* a FontWindow, without the last two fields */
    MenuScreen *grid = current_menu_page->focus;

    if (item_available[grid->data.grid.cells[grid->data.grid.selected_cell].id] == 0) {
        return 0;
    }
    if (screen->data.preview.moby != 0) {
        DrawMobyList((int)screen->data.preview.moby, 1);
        if (screen->data.preview.second_moby != 0) {
            DrawMobyList((int)screen->data.preview.second_moby, 1);
        }
        return MENU_DRAW_MIDDLE;
    }
    SetupGifPaging(0);
    pack_image_descriptor(window, screen);
    ((FontWindow *)window)->line_height = 16;
    ((FontWindow *)window)->flags = FONT_WINDOW_CENTER_X | FONT_WINDOW_CENTER_Y;
    font_print_window_regular(window, MENU_TEXT_COLOUR, msg_string(TEXT_USES_NO_AMMO), -1);
    DoGifPaging();
    return MENU_DRAW_CORNER;
}
