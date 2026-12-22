/* The sky of Novalis. It does what draw_level_sky in src/overlays/l00_veldin1/sky_shells.c does for the other levels.
   Starts at 0x00252E80 (was initonce_00252E80.c). */
#include "common.h"
#include "include_asm.h"
#include "game/render/skyfunc.h"
#include "overlays/shared/sky_particles.h"
#include "enums/level.h"
#include "game/render/vuchain.h"
#include "structs/gs_packet.h"

extern int g_current_level_index MACRO_ADDR;
extern int depth_buffer_address MACRO_ADDR;

/* Draws the sky, then sets the depth and alpha tests for what is drawn after it. This code is only in Novalis, so the
   level is always that one. */
void l01_draw_level_sky(void) {
    SetupSkyGifPaging();
    if (g_current_level_index == LEVEL_NOVALIS) {
        update_sky_shells_animated();
    } else {
        update_sky_shells_static();
    }
    DoSkyGifPaging();
    VU1_addGSregister(GS_REG_TEST, GS_TEST_ALPHA(96) | GS_FAIL_COLOUR | GS_DEPTH_CLOSER);
    VU1_addGSregister(GS_REG_ZBUF, GS_ZBUF_24(depth_buffer_address));
}
