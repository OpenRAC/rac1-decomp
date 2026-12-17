/* The JP version. The shared one, in src/game/ui/pause.c, says what it does. */
int draw_selected_menu_item_text(MenuScreen *screen) {
    MenuScreen *list = current_menu_page->focus;
    int planet = list->data.list.items[list->data.list.selected].param.value;

    SetupGifPaging(0);
    if (planet == -1) {
        FontPrintCenter(screen->width / 2, screen->height / 2 - 8, MENU_TEXT_COLOUR, msg_string(TEXT_ALL_LEVELS), -1);
    } else {
        FontPrintCenter(screen->width / 2, screen->height / 3 - 8, MENU_TEXT_COLOUR,
                        msg_string(level_select_texts[planet].planet), -1);
        FontPrintCenter(screen->width / 2, screen->height * 2 / 3 - 8, MENU_TEXT_COLOUR,
                        msg_string(level_select_texts[planet].place), -1);
    }
    DoGifPaging();
    return MENU_DRAW_CORNER;
}
