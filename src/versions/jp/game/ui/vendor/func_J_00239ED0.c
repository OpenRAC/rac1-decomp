#include "versions/jp.h"
/* set_scrolling_status_message as the JP version has it: the text that scrolls over the vendor starts again with SRC,
   after 36 spaces. A letter after a "b" gets a colour of its own, and other colour codes are left out. */
void set_scrolling_status_message_jp(unsigned char *src) {
    VendorState *vendor = &vendor_state;
    VendorState *same_vendor;
    unsigned char *d;
    int i;

    FastMemSet(vendor->status, 0x20202020, 36);
    d = (unsigned char *)(vendor->status + 0x24);
    for (i = 0; src[i] != 0; i++) {
        if (src[i] == 'b') {
            *d = 15;
            i++;
            d++;
            *d = src[i];
            d++;
            *d = 8;
        } else {
            if ((unsigned char)(src[i] - 8) < 8) {
                continue;
            }
            *d = src[i];
        }
        d++;
    }
    *d = 0;
    same_vendor = &vendor_state;
    same_vendor->status_scroll = 0;
}
