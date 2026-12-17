/* The JP version. The shared one, in src/game/ui/pause.c, says what it does. */
int draw_selected_item_ammo(MenuScreen *screen) {
    char text[80];
    short window[10]; /* a FontWindow, without the last two fields */
    MenuScreen *grid = current_menu_page->focus;
    int item = grid->data.grid.cells[grid->data.grid.selected_cell].id;
    int have, most;
    VendorItemPrice *price;

    if (item_available[item] == 0) {
        return 0;
    }
    have = weapon_ammo_counts[item];
    price = &vendor_item_prices[item];
    most = price->max_ammo;
    VU1_addGSregister(GS_REG_ALPHA, GS_BLEND_MIX);
    VU1_addGSregister(GS_REG_TEST, GS_TEST_ALPHA(0));
    if (price->ammo_price == 0) {
        sprintf(text, msg_string(TEXT_NO_AMMO));
    } else {
        char *end;
        if (have < 1000) {
            end = text + sprintf(text, ammo_count_decimal_format, have);
        } else {
            end = text + sprintf(text, ammo_count_grouped_decimal_format, have / 1000, have % 1000);
        }
        if (most < 1000) {
            sprintf(end, fmt_decimal, most);
        } else {
            sprintf(end, fmt_number_thousands, most / 1000, most % 1000);
        }
    }
    SetupGifPaging(0);
    pack_image_descriptor(window, screen);
    ((FontWindow *)window)->line_height = 16;
    ((FontWindow *)window)->flags = FONT_WINDOW_CENTER_X | FONT_WINDOW_CENTER_Y;
    font_print_window_regular(window, MENU_TEXT_COLOUR, text, -1);
    DoGifPaging();
    return MENU_DRAW_CORNER;
}
