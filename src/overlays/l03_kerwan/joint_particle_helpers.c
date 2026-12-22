/* Level 3 (Kerwan): the sparks of one cutscene. See docs/game/kerwan.md. Starts at 0x0022D028 (was
   initonce_0022D028.c). */
#include "common.h"
#include "include_asm.h"
#include "asm_functions/executable.h"
#include "game/moby/mobyutil.h"
#include "overlays/shared/moby_ground_collision.h"
#include "enums/level.h"
#include "overlays/shared/moby_frame_packet.h"
#include "structs/cutscene.h"
#include "structs/moby.h"

/* KEPT: `life` before `size`; spawn_growing_particle has them the other way round, but the registers are the same. */
extern void spawn_growing_particle(void *pos, void *vel, int color_start, int color_end, int life, float size);
extern int g_current_level_index MACRO_ADDR;
extern float g_frame_time MACRO_ADDR;
extern CutsceneState kerwan_cutscene_state;

#define SPARK_SCENE 5
#define SPARK_ACTOR 3 /* in CutsceneState.mobys */

/* In scene 5, from tick 900 to 1100, lets four particles a frame fly from the first two points of the fourth
   actor. update_cutscene_playback calls it on Kerwan. In the data of PAL v2.00 scene 5 (Robot Qwark) has only one
   actor, so which scene this was made for is not known. */
void emit_cutscene_sparks(void) {
    float pos[4], velocity[4];
    CutsceneState *state;
    Moby *actor;
    int i;
    if (g_current_level_index != LEVEL_KERWAN) {
        return;
    }
    state = &kerwan_cutscene_state;
    if (state->scene != SPARK_SCENE) {
        return;
    }
    if (scale_ticks(900) >= state->frame) {
        return;
    }
    if (state->frame >= scale_ticks(1100)) {
        return;
    }
    actor = state->mobys[SPARK_ACTOR];
    if (!actor) {
        return;
    }
    for (i = 0; i < 4; i++) {
        float yaw, pitch, speed;
        int least, most, life;
        clear_vector(velocity);
        moby_point_position(actor, i % 2, pos);
        yaw = random_angle_radians();
        pitch = random_angle_radians();
        speed = random_float_between(g_frame_time * 0.7f, g_frame_time * 2.2f);
        BuildSphericalOffset(velocity, speed, yaw, pitch);
        least = scale_ticks(12);
        most = scale_ticks(35);
        life = random_int_between(least, most);
        spawn_growing_particle(pos, velocity, 0x80808080, 0x808080, life, 147000.0f);
    }
}
