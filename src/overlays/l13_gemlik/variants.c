/* The sky of Gemlik Base (level 13). */
#include "common.h"
#include "include_asm.h"
#include "game/render/skyfunc.h"
#include "overlays/shared/sky_particles.h"
#include "enums/level.h"
#include "game/render/vuchain.h"
#include "structs/gs_packet.h"

extern int g_current_level_index MACRO_ADDR;

extern int depth_buffer_address MACRO_ADDR;
/* Draws the sky: three shells and particles. The other half of the test is for another level and does not run here
   (assumed). Then it sets the depth and alpha tests for what comes after the sky. */
void l13_draw_level_sky(void) {
    SetupSkyGifPaging();
    if (g_current_level_index == LEVEL_GEMLIK) {
        draw_three_sky_shells_with_particles();
    } else {
        update_sky_shells_static();
    }
    DoSkyGifPaging();
    VU1_addGSregister(GS_REG_TEST, GS_TEST_ALPHA(96) | GS_FAIL_COLOUR | GS_DEPTH_CLOSER);
    VU1_addGSregister(GS_REG_ZBUF, GS_ZBUF_24(depth_buffer_address));
}
