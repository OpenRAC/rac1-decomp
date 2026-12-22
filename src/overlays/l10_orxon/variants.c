/* The sky of Orxon (level 10). The function was found after the first split of the level, so it has a file of its own.
   tools/overlay_variants.py added it. */
#include "common.h"
#include "include_asm.h"
#include "game/render/skyfunc.h"
#include "overlays/shared/sky_particles.h"
#include "enums/level.h"
#include "game/render/vuchain.h"
#include "structs/gs_packet.h"

extern int g_current_level_index MACRO_ADDR;

extern int depth_buffer_address MACRO_ADDR;
/* Draws the sky of Orxon: its shells, which turn. For another level number it draws a sky that stands still, which
   cannot happen here. Then it sets the depth and alpha tests for what comes after the sky. */
void l10_draw_level_sky(void) {
    SetupSkyGifPaging();
    if (g_current_level_index == LEVEL_ORXON) {
        draw_sky_shells_with_scaled_phase_rotation();
    } else {
        update_sky_shells_static();
    }
    DoSkyGifPaging();
    VU1_addGSregister(GS_REG_TEST, GS_TEST_ALPHA(96) | GS_FAIL_COLOUR | GS_DEPTH_CLOSER);
    VU1_addGSregister(GS_REG_ZBUF, GS_ZBUF_24(depth_buffer_address));
}
