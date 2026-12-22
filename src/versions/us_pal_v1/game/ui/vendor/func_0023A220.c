/* The US and PAL v1.00 version. The shared one, in src/game/ui/vendor.c, says what it does. */
void render_vendor_buy_label_pass(char *unused, int width, int height) {
    FontWindow window;
    VendorState *vendor;
    int selected;
    int text_id;
    int price;
    int row_size = sizeof(VendorItemPrice); /* KEPT: the size in a variable keeps the order of the multiply */

    draw_framebuffer_rect(0, 0, 0x200, 128, 0x200, 128, 0);
    ((void *(*)(void *, int, int))libc_memset)(&window, 0, sizeof(window));
    window.bottom = height;
    window.right = width;
    window.x = width >> 1;
    window.y = (height >> 1) - 7;
    window.line_height = 16;
    window.flags = FONT_WINDOW_CENTER_X;
    if (vendor_state.buy_step != VENDOR_BUY_NONE) {
        text_id = 0;
        if (vendor_state.rows[vendor_state.selected].is_ammo == 1 &&
            weapon_ammo_counts[vendor_state.rows[vendor_state.selected].item] >=
                ((VendorItemPrice *)((char *)vendor_item_prices +
                                     vendor_state.rows[vendor_state.selected].item * row_size))
                    ->max_ammo) {
            text_id = TEXT_BACK;
        } else {
            vendor = &vendor_state;
            if (vendor->rows[vendor->selected].is_ammo == 1) {
                if (vendor->is_portable) {
                    price = vendor_item_prices[vendor->rows[vendor->selected].item].ammo_price_alt;
                } else {
                    price = vendor_item_prices[vendor->rows[vendor->selected].item].ammo_price;
                }
                text_id = TEXT_BACK;
                if (gBolts >= price)
                    text_id = TEXT_BUY;
            } else {
                int cost;
                if (gHavePersuader[0] != 0) {
                    cost = vendor_item_prices[vendor->rows[vendor->selected].item].discount_price;
                } else {
                    cost = vendor_item_prices[vendor->rows[vendor->selected].item].price;
                }
                text_id = TEXT_BACK;
                if (gBolts >= cost)
                    text_id = TEXT_YES_CROSS;
            }
        }
    } else {
        text_id = TEXT_BUY;
    }
    if (text_id != 0) {
        window.flags |= FONT_WINDOW_MEASURE;
        font_print_window_small(&window, 0x80F0F0F0L, msg_string(TEXT_BUY), -1);
        window.flags ^= FONT_WINDOW_MEASURE;
        window.y = (height - window.text_height) >> 1;
        font_print_window_small(&window, 0x80F0F0F0L, msg_string(TEXT_BUY), -1);
    }
}
