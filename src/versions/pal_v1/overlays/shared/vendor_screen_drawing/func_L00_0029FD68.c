/* The PAL v1.00 version. The shared one, in src/overlays/shared/vendor_screen_drawing.c, says what it does. */
void draw_vendor_purchase_text(void *m, int x, int y) {
    TBox box;
    char text[256];
    int cost;
    int message_id;
    int text_x;
    unsigned short ammo_cost;
    char *fmt;
    int total;

    draw_framebuffer_rect(0, 0, 0x200, 128, 0x200, 128, 0);
    {
        int n = sizeof(box);
        libc_memset((void *)&box, 0, n);
    }
    box.half_x = x / 2;
    box.half_y = y / 2;
    box.left = x - 8;
    box.top = y - 8;
    box.width = 16;
    box.style = 3;
    box.y = (short)y;
    box.x = (short)x;

    if (MENU.rows[MENU.f58].fD4 == 1 &&
        weapon_ammo_counts[MENU.rows[MENU.f58].fD0] >= item_price_table[MENU.rows[MENU.f58].fD0].max_ammo) {
        message_id = TEXT_MAXED_OUT;
        goto message;
    }
    if (MENU.rows[MENU.f58].fD4 != 1)
        goto purchase;
    if (MENU.f40)
        ammo_cost = item_price_table[MENU.rows[MENU.f58].fD0].ammo_price_alt;
    else
        ammo_cost = item_price_table[MENU.rows[MENU.f58].fD0].ammo_price;
    if (gBolts < ammo_cost)
        goto no_money;
    DrawMobyList(MENU.f20 + 0x500, 1);
    box.half_y = 6;
    box.style = 1;
    font_print_window_small((void *)&box, 0x80f0f0f0L, msg_string(TEXT_HOW_MANY), -1);
    sprintf(text, vendor_purchase_decimal_format, vendor_buy_quantity);
    if (vendor_buy_quantity >= 100)
        text_x = 23;
    else {
        if (vendor_buy_quantity < 10)
            goto quantity_small;
        text_x = 30;
    }
    FontPrintSmall(text_x, 50, 0x80f0f0f0L, text, -1);
    goto quantity_done;
quantity_small:
    FontPrintSmall(37, 50, 0x80f0f0f0L, text, -1);
quantity_done:
    FontPrintSmall(12, 50, 0x80f0f0f0L, vendor_quantity_left_label, -1);
    FontPrintSmall(64, 50, 0x80f0f0f0L, vendor_quantity_right_label, -1);
    fmt = vendor_purchase_decimal_format;
    if (MENU.f40)
        total = vendor_buy_quantity * item_price_table[MENU.rows[MENU.f58].fD0].ammo_price_alt;
    else
        total = vendor_buy_quantity * item_price_table[MENU.rows[MENU.f58].fD0].ammo_price;
    sprintf(text, fmt, total);
    font_print_right_small(64, 76, 0x80f0f0f0L, text, -1);
    return;
no_money:
    message_id = TEXT_CANT_AFFORD_IT;
message:
    font_print_window_small((void *)&box, 0x80f0f0f0L, msg_string(message_id), -1);
    return;
purchase:
    cost = gHavePersuader ? item_price_table[MENU.rows[MENU.f58].fD0].discount_price
                          : item_price_table[MENU.rows[MENU.f58].fD0].price;
    if (gBolts >= cost) {
        FontPrintSmall(6, 6, 0x80f0f0f0L, msg_string(TEXT_PURCHASE), -1);
        FontPrintSmall(2, 32, 0x80f0f0f0L, msg_string(TEXT_YES_CROSS), -1);
        FontPrintSmall(2, 62, 0x80f0f0f0L, msg_string(TEXT_NO_TRIANGLE), -1);
    } else {
        font_print_window_small((void *)&box, 0x80f0f0f0L, msg_string(TEXT_CANT_AFFORD_IT), -1);
    }
}
