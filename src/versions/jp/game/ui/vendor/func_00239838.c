#include "versions/jp.h"
extern int D_0018CC14;
extern int D_00161174 SDATA(D_00161174);
extern void set_scrolling_status_message_jp(unsigned char *);
extern void draw_text_scaled_normal_jp(int, float, float, char *, int, float);

/* The JP version. The shared one, in src/game/ui/vendor.c, says what it does. */
void update_scrolling_status_message(void) {
    VendorState *vendor;
    VendorState *same_vendor;
    draw_framebuffer_rect(0, 0, 0x200, 128, 0x200, 128, 0);
    if ((game_frame_counter & 0x1F) < 16) {
        D_0018CC14 = D_00161174 & 0xFFFFFF;
    } else {
        D_0018CC14 = D_00161174;
    }
    vendor = &vendor_state;
    if (libc_strlen(vendor->status) - vendor->status_scroll / 20 > 0) {
        vendor->status_scroll += 2;
    } else {
        set_scrolling_status_message_jp(
            (unsigned char *)msg_string(scrolling_status_message_ids[random_integer_below(24)]));
    }
    same_vendor = &vendor_state;
    draw_text_scaled_normal_jp(D_00161174, -same_vendor->status_scroll, 7.0f, same_vendor->status, -1, 1.25f);
    draw_framebuffer_rect(0, 0, 4, 64, 0x200, 128, 0);
    draw_framebuffer_rect(226, 0, 230, 64, 0x200, 128, 0);
}
