/* Veldin (return), level 18: one helper of the robot of Drek (drek_final_boss_robot_update). It is in the middle of the
   code for mobys that all levels have; only this level has it. */
#include "common.h"
#include "structs/hero.h"
#include "structs/moby.h"
#include "structs/target_info.h"
#include "asm_functions/executable.h"
#include "overlays/shared/moby_ground_collision.h"

extern int truncate_float_to_s32(float);

extern Hero g_hero;

/* Makes the radius of a moby for weapons (MobyTargetInfo.radius, in eighths of a metre) grow with its distance to the
   hero: `scale` times that distance, less one eighth. The weapons that add the radius to their range then reach it from
   further away. */
void set_weapon_radius_from_hero_distance(Moby *moby, float scale) {
    MobyTargetInfo *info;
    int radius;

    if (moby == 0) {
        return;
    }
    info = get_moby_target_info_lvl(moby);
    if (info == 0) {
        return;
    }
    radius = truncate_float_to_s32(fast_vec_dist(&g_hero.motion.pos, &moby->pos) * 8.0f * scale) - 1;
    if (radius >= 256) {
        radius = 255;
    } else if (radius < 0) {
        radius = 0;
    }
    info->radius = radius;
}
