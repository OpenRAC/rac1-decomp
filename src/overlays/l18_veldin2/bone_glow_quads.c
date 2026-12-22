/* Veldin (return), level 18: the two lamps on the seat of an actor in the scenes, as on the seat of the robot of Drek
   (render_drek_boss_joint_glows in drek_boss_fight.c). scene_effects_update has them drawn.
   A file of its own, built with -mno-split-addresses (config/file_cflags.txt): the functions round it do not build with
   that (docs/build/build-fidelity.md, "Flags"). */
#include "common.h"
#include "structs/moby.h"
#include "structs/vector.h"
#include "asm_functions/executable.h"
#include "game/math/fastfunc.h"
#include "game/moby/mobyfunc.h"
#include "overlays/shared/moby_path_and_manipulators.h"

extern int veldin2_frame_count;
extern int drek_boss_rider_glow_period; /* 60 ticks */
extern int drek_boss_rider_glow_color_a;
extern int drek_boss_rider_glow_color_b;
extern float drek_boss_rider_glow_offset; /* towards the camera: -0.15 */
extern float drek_boss_rider_glow_size; /* 0.25 */
extern float deplanetizer_bone_glow_offset_scale_gp SDATA(deplanetizer_bone_glow_offset_scale_gp); /* 0.125 */

/* A full turn, as this game writes it here; exact is 6.28318. */
#define GLOW_TURN 6.18318f

/* Draws the lamps: at joints 1 and 2, an eighth of the joint's z axis below them. Their colour goes to and fro once per
   second. */
void draw_drek_seat_lamps(Moby *actor) {
    float pos[4];
    float joint[4][4];
    float up[4];
    int period = scale_ticks(drek_boss_rider_glow_period);
    float wave = IntToFloat(veldin2_frame_count % period);
    int color;
    wave = wave / IntToFloat(period);
    wave = wave * GLOW_TURN;
    wave = FastSin(wave - 3.14159f);
    color = FastTweenColor(drek_boss_rider_glow_color_a, drek_boss_rider_glow_color_b, wave * 0.5f + 0.5f);
    get_moby_joint_matrix_in_level(actor, 1, joint);
    FastVecScale(up, joint[2], deplanetizer_bone_glow_offset_scale_gp);
    FastVecSub(pos, joint[3], up);
    draw_glow_facing_camera(pos, color, drek_boss_rider_glow_size, drek_boss_rider_glow_offset);
    get_moby_joint_matrix_in_level(actor, 2, joint);
    FastVecScale(up, joint[2], deplanetizer_bone_glow_offset_scale_gp);
    FastVecSub(pos, joint[3], up);
    draw_glow_facing_camera(pos, color, drek_boss_rider_glow_size, drek_boss_rider_glow_offset);
}
