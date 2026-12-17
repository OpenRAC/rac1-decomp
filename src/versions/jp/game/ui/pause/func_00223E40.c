/* The JP version. The shared one, in src/game/ui/pause.c, says what it does. */
int draw_menu_selection_text(MenuScreen *screen) {
    MenuSystem *menu = &menu_system;
    MemoryCardState *card = &memory_card_state;
    int planet = card->card[0].slots[menu->current->focus->data.save.slot].level;

    SetupGifPaging(0);
    if (card->state < 3 && card->job < 0 && menu->card_idle_frames >= 11 && card->card[0].type == 2) {
        if (planet == -1) {
            FontPrintCenter(screen->width / 2, screen->height / 2 - 8, MENU_TEXT_COLOUR, msg_string(TEXT_EMPTY), -1);
        } else {
            FontPrintCenter(screen->width / 2, 4, MENU_TEXT_COLOUR, msg_string(level_select_texts[planet].planet), -1);
            FontPrintCenter(screen->width / 2, 20, MENU_TEXT_COLOUR, msg_string(level_select_texts[planet].place), -1);
        }
    }
    DoGifPaging();
    return MENU_DRAW_CORNER;
}
