/* The queue of functions that run after the camera update. Starts at 0x001FC308 (was camera_001FC308.c). */
#include "common.h"
#include "include_asm.h"
#include "structs/camera.h"

#define CAMERA_CALLBACK_MAX 16

extern int camera_update_callback_count MACRO_ADDR;
extern int camera_update_callbacks[];

/* Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py: src/overlays/shared/gameplay/camera/001fc008.c, FUN_L02_001fc008. */
/* Queues fn to run once after the next camera update. A full queue drops it. */
void register_camera_update_callback(int fn) {
    int i;

    if (camera_update_callback_count < CAMERA_CALLBACK_MAX) {
        for (i = 0; i < camera_update_callback_count; i++) {
            if (fn == camera_update_callbacks[i]) {
                return;
            }
        }
        camera_update_callbacks[camera_update_callback_count++] = fn;
    }
}
