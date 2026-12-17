/* The JP version. The shared one, in src/game/ui/vendor.c, says what it does. */
void render_vendor_item_details_pass(void) {
    char text[256];
    int width;

    draw_framebuffer_rect(0, 0, 0x200, 128, 0x200, 128, 0);
    DrawMobyList(&vendor_state.models[VENDOR_MODEL_ITEM], 1);
    DrawMobyList(&vendor_state.models[VENDOR_MODEL_PRICE_BOLT], 1);
    if (vendor_state.rows[vendor_state.selected].is_ammo == 1) {
        FontPrintSmall(6, 8, 0x80F0F0F0L,
                       msg_string(item_info_table[vendor_state.rows[vendor_state.selected].item].name_id), -1);
        FontPrintSmall(24, 24, 0x80F0F0F0L, msg_string(TEXT_AMMO), -1);
        format_scaled_display_value(text, vendor_item_prices[vendor_state.rows[vendor_state.selected].item].ammo_price);
        font_print_right_small(118, 101, 0x80F0F0F0L, text, -1);
        if (vendor_state.is_portable != 0) {
            width = measure_text_width_regular((unsigned char *)text, -1);
            append_screen_rect_packet(0x75 - width, 109, 123, 112, 0x20959544L, 0);
            append_screen_rect_packet(0x76 - width, 109, 122, 112, 0x30959544L, 0);
            append_screen_rect_packet(0x77 - width, 109, 121, 112, 0x40959544L, 0);
            append_screen_rect_packet(0x78 - width, 109, 120, 112, 0x50959544L, 0);
            append_screen_rect_packet(0x79 - width, 109, 119, 112, 0x60959544L, 0);
            append_screen_rect_packet(0x7A - width, 109, 118, 112, 0x70959544L, 0);
            append_screen_rect_packet(0x7B - width, 109, 117, 112, 0x80959544L, 0);
            format_scaled_display_value(
                text, vendor_state.is_portable
                          ? vendor_item_prices[vendor_state.rows[vendor_state.selected].item].ammo_price_alt
                          : vendor_item_prices[vendor_state.rows[vendor_state.selected].item].ammo_price);
            font_print_right_small(118, 85, 0x80F0F0F0L, text, -1);
        }
    } else {
        FontPrintSmall(6, 8, 0x80F0F0F0L,
                       msg_string(item_info_table[vendor_state.rows[vendor_state.selected].item].name_id), -1);
        format_scaled_display_value(text, vendor_item_prices[vendor_state.rows[vendor_state.selected].item].price);
        font_print_right_small(118, 101, item_available_b[ITEM_PERSUADER] ? 0x80808080L : 0x80F0F0F0L, text, -1);
        if (item_available_b[ITEM_PERSUADER] != 0) {
            width = measure_text_width_regular((unsigned char *)text, -1);
            append_screen_rect_packet(0x75 - width, 109, 123, 112, 0x20959544L, 0);
            append_screen_rect_packet(0x76 - width, 109, 122, 112, 0x30959544L, 0);
            append_screen_rect_packet(0x77 - width, 109, 121, 112, 0x40959544L, 0);
            append_screen_rect_packet(0x78 - width, 109, 120, 112, 0x50959544L, 0);
            append_screen_rect_packet(0x79 - width, 109, 119, 112, 0x60959544L, 0);
            append_screen_rect_packet(0x7A - width, 109, 118, 112, 0x70959544L, 0);
            append_screen_rect_packet(0x7B - width, 109, 117, 112, 0x80959544L, 0);
            format_scaled_display_value(
                text, item_available_b[ITEM_PERSUADER]
                          ? vendor_item_prices[vendor_state.rows[vendor_state.selected].item].discount_price
                          : vendor_item_prices[vendor_state.rows[vendor_state.selected].item].price);
            font_print_right_small(118, 85, 0x80F0F0F0L, text, -1);
        }
    }
}
