/* Only in PAL v1.00, with the code of src/game/ui/vendor.c. */
void func_E1_00238C70(void) {
    Vendor *v;
    int idx;
    int price;

    draw_framebuffer_rect(0, 0, 0x200, 128, 0x200, 128, 0);
    v = &vendor_state_v;
    if (v->sel != 0) {
        idx = v->idx;
        if (v->slots[idx].kind == 1 && weapon_ammo_counts[v->slots[idx].type] >=
                                           ((WeaponInfo *)(vendor_item_prices + v->slots[idx].type * 24))->max) {
            return;
        }
        if (v->slots[idx].kind == 1) {
            if (v->alt) {
                price = ((WeaponInfo *)(vendor_item_prices + v->slots[idx].type * 24))->priceAlt;
            } else {
                price = ((WeaponInfo *)(vendor_item_prices + v->slots[idx].type * 24))->price;
            }
            if (gBolts >= price) {
                FontPrintCenterSmall(40, 20, 0x80F0F0F0L, msg_string(TEXT_EXIT), -1);
            }
        } else {
            if (gHavePersuader[0] != 0) {
                price = ((struct { WeaponInfoA a[1]; } *)vendor_item_prices)->a[v->slots[idx].type].second;
            } else {
                price = ((WeaponInfoA *)(vendor_item_prices + v->slots[idx].type * 24))->first;
            }
            if (gBolts >= price) {
                FontPrintCenterSmall(40, 20, 0x80F0F0F0L, msg_string(TEXT_NO_TRIANGLE), -1);
            }
        }
    } else {
        FontPrintCenterSmall(40, 20, 0x80F0F0F0L, msg_string(TEXT_EXIT), -1);
    }
}
