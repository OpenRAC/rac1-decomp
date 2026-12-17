/* The PAL v1.00 version. The shared one, in src/overlays/shared/vendor_screen_drawing.c, says what it does. */
void draw_vendor_purchase_text(void *m, int x, int y) {
    FontWindow window;
    char text[256];
    int cost;
    int message_id;
    int text_x;
    unsigned short ammo_cost;
    char *fmt;
    int total;

    draw_framebuffer_rect(0, 0, 512, 128, 512, 128, 0);
    {
        int size = sizeof(window);
        libc_memset(&window, 0, size);
    }
    window.x = x / 2;
    window.y = y / 2;
    window.text_width = x - 8;
    window.text_height = y - 8;
    window.line_height = 16;
    window.flags = FONT_WINDOW_CENTER_X | FONT_WINDOW_CENTER_Y;
    window.bottom = (short)y;
    window.right = (short)x;

    if (vendor_menu.rows[vendor_menu.selected].is_ammo == 1 &&
        weapon_ammo_counts[vendor_menu.rows[vendor_menu.selected].item] >=
            item_price_table[vendor_menu.rows[vendor_menu.selected].item].max_ammo) {
        message_id = TEXT_MAXED_OUT;
        goto message;
    }
    if (vendor_menu.rows[vendor_menu.selected].is_ammo != 1)
        goto purchase;
    if (vendor_menu.is_portable)
        ammo_cost = item_price_table[vendor_menu.rows[vendor_menu.selected].item].ammo_price_alt;
    else
        ammo_cost = item_price_table[vendor_menu.rows[vendor_menu.selected].item].ammo_price;
    if (gBolts < ammo_cost)
        goto no_money;
    DrawMobyList(&vendor_menu.models[VENDOR_MODEL_BUY_BOLT], 1);
    window.y = 6;
    window.flags = FONT_WINDOW_CENTER_X;
    font_print_window_small(&window, 0x80F0F0F0L, msg_string(TEXT_HOW_MANY), -1);
    sprintf(text, vendor_purchase_decimal_format, vendor_buy_quantity);
    if (vendor_buy_quantity >= 100)
        text_x = 23;
    else {
        if (vendor_buy_quantity < 10)
            goto quantity_small;
        text_x = 30;
    }
    FontPrintSmall(text_x, 50, 0x80F0F0F0L, text, -1);
    goto quantity_done;
quantity_small:
    FontPrintSmall(37, 50, 0x80F0F0F0L, text, -1);
quantity_done:
    FontPrintSmall(12, 50, 0x80F0F0F0L, vendor_quantity_left_label, -1);
    FontPrintSmall(64, 50, 0x80F0F0F0L, vendor_quantity_right_label, -1);
    fmt = vendor_purchase_decimal_format;
    if (vendor_menu.is_portable)
        total = vendor_buy_quantity * item_price_table[vendor_menu.rows[vendor_menu.selected].item].ammo_price_alt;
    else
        total = vendor_buy_quantity * item_price_table[vendor_menu.rows[vendor_menu.selected].item].ammo_price;
    sprintf(text, fmt, total);
    font_print_right_small(64, 76, 0x80F0F0F0L, text, -1);
    return;
no_money:
    message_id = TEXT_CANT_AFFORD_IT;
message:
    font_print_window_small(&window, 0x80F0F0F0L, msg_string(message_id), -1);
    return;
purchase:
    cost = gHavePersuader ? item_price_table[vendor_menu.rows[vendor_menu.selected].item].discount_price
                          : item_price_table[vendor_menu.rows[vendor_menu.selected].item].price;
    if (gBolts >= cost) {
        FontPrintSmall(6, 6, 0x80F0F0F0L, msg_string(TEXT_PURCHASE), -1);
        FontPrintSmall(2, 32, 0x80F0F0F0L, msg_string(TEXT_YES_CROSS), -1);
        FontPrintSmall(2, 62, 0x80F0F0F0L, msg_string(TEXT_NO_TRIANGLE), -1);
    } else {
        font_print_window_small(&window, 0x80F0F0F0L, msg_string(TEXT_CANT_AFFORD_IT), -1);
    }
}
