/* The JP version. The shared one, in src/game/ui/pause.c, says what it does. */
int draw_menu_selection_text(char *arg0) {
    char *g = menu_system;
    MemoryCardState *b = (MemoryCardState *)memory_card_state;
    int row = b->card[0].slots[*(int *)(*(char **)(*(char **)(g + 4) + 0x40) + 0x40)].id;

    SetupGifPaging(0);
    if (b->state < 3 && b->err < 0 && *(int *)(g + 0x154) >= 11 && b->card[0].type == 2) {
        if (row == -1) {
            FontPrintCenter(*(int *)(arg0 + 0x20) / 2, *(int *)(arg0 + 0x24) / 2 - 8, 0x80FFA888L,
                            msg_string(TEXT_EMPTY), -1);
        } else {
            FontPrintCenter(*(int *)(arg0 + 0x20) / 2, 4, 0x80FFA888L, msg_string(planet_icon_rows_i[row].a), -1);
            FontPrintCenter(*(int *)(arg0 + 0x20) / 2, 20, 0x80FFA888L, msg_string(planet_icon_rows_i[row].b), -1);
        }
    }
    DoGifPaging();
    return 2;
}
