#include "versions/pal_v1.h"
/* Menu_RunStateHandler as the US and PAL v1.00 versions have it: it runs the handler of the step, and does not look for
   a failed save or load first. */
void Menu_RunStateHandler_v1(void) {
    int old = mode_freeze_state;

    menu_state_handlers[old]();
    menu_state_frame_count++;
    if (mode_freeze_state != old) {
        menu_state_frame_count = 0;
    }
}
