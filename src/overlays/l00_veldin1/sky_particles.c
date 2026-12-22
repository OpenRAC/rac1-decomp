/* The sky of Veldin (level 0). draw_level_sky in sky_shells.c calls it.
   Starts at 0x0028A608 (was shrubproc_0028A608.c). */
#include "common.h"
#include "include_asm.h"
#include "structs/vector.h"
#include "asm_functions/shared_levels.h"
#include "asm_functions/executable.h"
#include "game/render/vuchain.h"
#include "game/render/skyfunc.h"
#include "overlays/shared/sky_particles.h"
#include "structs/gs_packet.h"
#include "structs/sky.h"

extern Sky *sky_data MACRO_ADDR;
extern char sky_shell_matrix[];
extern int level_frame_counter MACRO_ADDR;

/* Draws the sky of Veldin: two shells, the particles in front of them, and three more shells. The fourth shell turns
   once in 32768 frames.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l00/unclassified_0023d968.c, FUN_L00_00289330. */
void draw_sky_shells_with_particles_and_rotating_shell(void) {
    Vec4 rot;

    sky_data->is_new = 0;
    SkyDrawShell(0);
    SkyDrawShell(1);
    if (sky_data->star_count == 0) {
        sky_particles_init(244, 12);
    }
    sky_particles_update();
    SkySpriteProc();
    VU1_addGSregister(GS_REG_ALPHA, GS_BLEND_MIX | GS_BLEND_FIXED(128));
    SkyDrawShell(2);
    qzero(&rot);
    rot.f[2] = (f32)(level_frame_counter & 0x7FFF) * DEG(360.0f / 32768.0f) - DEG(180);
    fast_euler_to_matrix(sky_shell_matrix, &rot);
    SkyDrawShell(3);
    set_identity_matrix(sky_shell_matrix);
    SkyDrawShell(4);
}
