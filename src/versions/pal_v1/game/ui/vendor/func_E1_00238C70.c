#include "versions/pal_v1.h"
/* draw_vendor_exit_label as the US and PAL v1.00 versions have it. During a purchase of an item, not only of ammo, it
   also shows a text if the player can pay. */
void draw_vendor_exit_label_v1(void) {
    VendorState *vendor;
    int selected;
    int price;

    draw_framebuffer_rect(0, 0, 0x200, 128, 0x200, 128, 0);
    vendor = &vendor_state;
    if (vendor->buy_step != VENDOR_BUY_NONE) {
        selected = vendor->selected;
        if (vendor->rows[selected].is_ammo == 1 && weapon_ammo_counts[vendor->rows[selected].item] >=
                                                       vendor_item_prices[vendor->rows[selected].item].max_ammo) {
            return;
        }
        if (vendor->rows[selected].is_ammo == 1) {
            if (vendor->is_portable) {
                price = vendor_item_prices[vendor->rows[selected].item].ammo_price_alt;
            } else {
                price = vendor_item_prices[vendor->rows[selected].item].ammo_price;
            }
            if (gBolts >= price) {
                FontPrintCenterSmall(40, 20, 0x80F0F0F0L, msg_string(TEXT_EXIT), -1);
            }
        } else {
            if (gHavePersuader[0] != 0) {
                price = vendor_item_prices[vendor->rows[selected].item].discount_price;
            } else {
                price = vendor_item_prices[vendor->rows[selected].item].price;
            }
            if (gBolts >= price) {
                FontPrintCenterSmall(40, 20, 0x80F0F0F0L, msg_string(TEXT_NO_TRIANGLE), -1);
            }
        }
    } else {
        FontPrintCenterSmall(40, 20, 0x80F0F0F0L, msg_string(TEXT_EXIT), -1);
    }
}
