/* The JP version. The shared one, in src/game/ui/vendor.c, says what it does. */
void render_vendor_item_details_pass(void) {
    char buf[256];
    int w;

    draw_framebuffer_rect(0, 0, 0x200, 128, 0x200, 128, 0);
    DrawMobyList(vendor_state_m.f20 + 0x100, 1);
    DrawMobyList(vendor_state_m.f20, 1);
    if (vendor_state_m.slots[vendor_state_m.idx].kind == 1) {
        FontPrintSmall(6, 8, 0x80F0F0F0L,
                       msg_string(item_info_table_t[vendor_state_m.slots[vendor_state_m.idx].id].text), -1);
        FontPrintSmall(24, 24, 0x80F0F0F0L, msg_string(TEXT_AMMO), -1);
        format_scaled_display_value(buf, vendor_item_prices_p[vendor_state_m.slots[vendor_state_m.idx].id].c);
        font_print_right_small(118, 101, 0x80F0F0F0L, buf, -1);
        if (vendor_state_m.f40 != 0) {
            w = measure_text_width_regular((unsigned char *)buf, -1);
            append_screen_rect_packet(0x75 - w, 109, 123, 112, 0x20959544L, 0);
            append_screen_rect_packet(0x76 - w, 109, 122, 112, 0x30959544L, 0);
            append_screen_rect_packet(0x77 - w, 109, 121, 112, 0x40959544L, 0);
            append_screen_rect_packet(0x78 - w, 109, 120, 112, 0x50959544L, 0);
            append_screen_rect_packet(0x79 - w, 109, 119, 112, 0x60959544L, 0);
            append_screen_rect_packet(0x7A - w, 109, 118, 112, 0x70959544L, 0);
            append_screen_rect_packet(0x7B - w, 109, 117, 112, 0x80959544L, 0);
            format_scaled_display_value(buf, vendor_state_m.f40
                                                 ? vendor_item_prices_p[vendor_state_m.slots[vendor_state_m.idx].id].d
                                                 : vendor_item_prices_p[vendor_state_m.slots[vendor_state_m.idx].id].c);
            font_print_right_small(118, 85, 0x80F0F0F0L, buf, -1);
        }
    } else {
        FontPrintSmall(6, 8, 0x80F0F0F0L,
                       msg_string(item_info_table_t[vendor_state_m.slots[vendor_state_m.idx].id].text), -1);
        format_scaled_display_value(buf, vendor_item_prices_p[vendor_state_m.slots[vendor_state_m.idx].id].a);
        font_print_right_small(118, 101, item_available_b[0x23] ? 0x80808080L : 0x80F0F0F0L, buf, -1);
        if (item_available_b[0x23] != 0) {
            w = measure_text_width_regular((unsigned char *)buf, -1);
            append_screen_rect_packet(0x75 - w, 109, 123, 112, 0x20959544L, 0);
            append_screen_rect_packet(0x76 - w, 109, 122, 112, 0x30959544L, 0);
            append_screen_rect_packet(0x77 - w, 109, 121, 112, 0x40959544L, 0);
            append_screen_rect_packet(0x78 - w, 109, 120, 112, 0x50959544L, 0);
            append_screen_rect_packet(0x79 - w, 109, 119, 112, 0x60959544L, 0);
            append_screen_rect_packet(0x7A - w, 109, 118, 112, 0x70959544L, 0);
            append_screen_rect_packet(0x7B - w, 109, 117, 112, 0x80959544L, 0);
            format_scaled_display_value(buf, item_available_b[0x23]
                                                 ? vendor_item_prices_p[vendor_state_m.slots[vendor_state_m.idx].id].b
                                                 : vendor_item_prices_p[vendor_state_m.slots[vendor_state_m.idx].id].a);
            font_print_right_small(118, 85, 0x80F0F0F0L, buf, -1);
        }
    }
}
