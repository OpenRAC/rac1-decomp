/* Batalia (level 8), second file: the big cannon of the walled city with its display, the four gunships that it fights,
   which are put together from many mobys, the bolt thief, and an older version of the bolts that nothing uses.
   What happens on the level: docs/game/batalia.md. The code starts at 0x002E0258. */
#include "common.h"
#include "include_asm.h"
#include "structs/hero.h"
#include "structs/moby.h"
#include "game/moby/mobyutil.h"
#include "asm_functions/shared_levels.h"
#include "data/executable.h"
#include "game/math/fastfunc.h"
#include "overlays/shared/moby_ground_collision.h"
#include "enums/moby_class.h"
#include "asm_functions/executable.h"
#include "game/moby/mobyfunc.h"
#include "game/render/draw.h"
#include "game/audio/sound.h"
#include "overlays/shared/hero_steering_and_tilt.h"
#include "overlays/shared/moby_frame_packet.h"
#include "game/render/vuchain.h"
#include "game/ui/hud.h"
#include "overlays/shared/sound_playback.h"
#include "callees.h"
#include "overlays/shared/alpha_fade_particle_updates.h"
#include "overlays/shared/camera_modes_and_scripts.h"
#include "overlays/shared/bolts_and_wrench.h"
#include "game/render/partupd.h"
#include "overlays/shared/scoutbot_and_paratrooper.h"
#include "overlays/l08_batalia/hero_idle_and_items.h"
#include "overlays/shared/geometry_quad_packet.h"
#include "overlays/l08_batalia/bomb_and_scoutbot.h"
#include "overlays/l08_batalia/commando_deserter_and_effects.h"
#include "overlays/l08_batalia/axis_roll_matrix.h"
#include "overlays/shared/moby_path_and_manipulators.h"
#include "overlays/shared/hero_animation_slots.h"
#include "overlays/shared/effect_particle_updates.h"
#include "overlays/shared/weapon_hud_and_counters.h"
#include "overlays/shared/moby_drops_and_death.h"
#include "enums/hero_state.h"
#include "structs/hud.h"
#include "enums/hud_icon.h"
#include "enums/cheat.h"
#include "structs/gs_packet.h"
#include "structs/moby_anim.h"
#include "structs/camera.h"
#include "structs/collision.h"
#include "structs/pad.h"
#include "structs/checkpoint.h"
#include "structs/color_fade.h"
#include "structs/hit_message.h"
#include "structs/knockback.h"
#include "structs/manipulator.h"
#include "structs/moby_ride.h"
#include "structs/target_info.h"
#include "structs/bolt_source.h"
#include "enums/game_mode.h"
#include "pvars/batalia.h"
#include "enums/ground_type.h"
extern Hero g_hero;

/* The corners of a picture on the screen: the middle of the screen is 0, 0. x and y are in pixels, the ones with 16 in
   sixteenths. The GS takes them in one word, with the depth above them; the nearest depth is used. */
#define NEAREST 0xFFFFF000000000L
#define NO_CORNERS(corners) \
    corners[3] = NEAREST;   \
    corners[2] = NEAREST;   \
    corners[1] = NEAREST;   \
    corners[0] = NEAREST
#define SCREEN_X(x) ((truncate_float_to_s32_r(x) << 4) + GS_CENTRE)
#define SCREEN_X16(x16) (truncate_float_to_s32_r(x16) + GS_CENTRE)
#define SCREEN_Y16(y16) ((unsigned int)((truncate_float_to_s32_r(y16) << 16) - (int)(GS_CENTRE << 16)))
#define SET_FOUR(array, value) array[0] = array[1] = array[2] = array[3] = value


extern long get_effect_tex(int) __asm__("func_001F4868");
extern void draw_quad(void *, void *, void *, long, int) __asm__("func_L02_0020BF88");
extern int truncate_float_to_s32_r(float) __asm__("func_001FA898");

extern char *batalia_mobys_r __asm__("D_L08_00160058") MACRO_ADDR;
extern int batalia_frame_count MACRO_ADDR;
extern unsigned char gCheats[] MACRO_ADDR;
extern float radar_distance_scale SDATA(batalia_cannon_hud_radar_distance_scale);
extern float dial_center_x SDATA(batalia_cannon_hud_dial_center_x);
extern float dial_center_y SDATA(batalia_cannon_hud_dial_center_y);
extern float dial_frame_half_width SDATA(batalia_cannon_hud_dial_frame_half_width);
extern float dial_frame_half_height SDATA(batalia_cannon_hud_dial_frame_half_height);
extern float health_dial_radius_x SDATA(batalia_cannon_hud_health_dial_radius_x);
extern float health_dial_radius_y SDATA(batalia_cannon_hud_health_dial_radius_y);
extern float needle_radius_x SDATA(batalia_cannon_hud_needle_radius_x);
extern float needle_radius_y SDATA(batalia_cannon_hud_needle_radius_y);
extern float radar_center_x SDATA(batalia_cannon_hud_radar_center_x);
extern float radar_center_y SDATA(batalia_cannon_hud_radar_center_y);
extern float radar_frame_half_width SDATA(batalia_cannon_hud_radar_frame_half_width);
extern float radar_frame_half_height SDATA(batalia_cannon_hud_radar_frame_half_height);
extern float rocket_marker_half_width SDATA(batalia_cannon_hud_linked_marker_half_width);
extern float rocket_marker_half_height SDATA(batalia_cannon_hud_linked_marker_half_height);
extern float ship_marker_half_width SDATA(batalia_cannon_hud_indexed_marker_half_width);
extern float ship_marker_half_height SDATA(batalia_cannon_hud_indexed_marker_half_height);
extern int frame_colour SDATA(batalia_cannon_hud_frame_colour);
extern int marker_blink_colour SDATA(batalia_cannon_hud_blink_marker_color);
extern int ship_marker_colour SDATA(batalia_cannon_hud_indexed_marker_color);
extern int rocket_marker_colour SDATA(batalia_cannon_hud_linked_marker_color);
extern int frame_texture_offset SDATA(batalia_cannon_hud_frame_texture_offset);
extern int marker_texture SDATA(batalia_cannon_hud_marker_texture);
extern int yaw_needle_texture SDATA(batalia_cannon_hud_yaw_needle_texture);
extern int pitch_needle_texture SDATA(batalia_cannon_hud_pitch_needle_texture);
extern int frame_uv0 SDATA(batalia_cannon_hud_frame_uv0);
extern int frame_uv1 SDATA(batalia_cannon_hud_frame_uv1);
extern int frame_uv2 SDATA(batalia_cannon_hud_frame_uv2);
extern int frame_uv3 SDATA(batalia_cannon_hud_frame_uv3);
extern int marker_uv0 SDATA(batalia_cannon_hud_marker_uv0);
extern int marker_uv1 SDATA(batalia_cannon_hud_marker_uv1);
extern int marker_uv2 SDATA(batalia_cannon_hud_marker_uv2);
extern int marker_uv3 SDATA(batalia_cannon_hud_marker_uv3);
extern int health_dial_uv0 SDATA(batalia_cannon_hud_health_dial_uv0);
extern int health_dial_uv1 SDATA(batalia_cannon_hud_health_dial_uv1);
extern int health_dial_uv2 SDATA(batalia_cannon_hud_health_dial_uv2);
extern int health_dial_uv3 SDATA(batalia_cannon_hud_health_dial_uv3);
extern int needle_uv0 SDATA(batalia_cannon_hud_needle_uv0);
extern int needle_uv1 SDATA(batalia_cannon_hud_needle_uv1);
extern int needle_uv2 SDATA(batalia_cannon_hud_needle_uv2);
extern int needle_uv3 SDATA(batalia_cannon_hud_needle_uv3);

#define DIAL_STEP DEG(11.25) /* one of the 32 slices */

/* The display while the hero sits in the cannon: a radar of the rockets and ships round it, what is left of its
   health, and the sights. In the radar ahead is up; a mark is as far from the middle as the thing is from the
   cannon. */
void draw_batalia_cannon_hud(Moby *moby) {
    long corners[4];
    int colours[4], uv[4];
    float offset[4];
    BataliaCannonVars *vars = (BataliaCannonVars *)moby->pvars;
    long texture;
    int segments;
    int i, j, k, n, sign, colour;
    int *ships;
    float sx, sy, angle, radius, fraction, next_angle;
    int x, y, next_x, next_y;
    int color_a, color_b;
    long base;
    VU1_addGSregister(GS_REG_ALPHA, GS_BLEND_MIX | GS_BLEND_FIXED(128));
    /* The radar at the bottom right: its frame, from one quarter mirrored */
    texture = get_effect_tex(frame_texture_offset + 40);
    uv[0] = frame_uv0;
    uv[1] = frame_uv1;
    uv[2] = frame_uv2;
    uv[3] = frame_uv3;
    SET_FOUR(colours, frame_colour);
    for (i = 0; i < 4; i++) {
        sx = (i & 1) ? -1.0f : 1.0f;
        sy = (i >= 2) ? -1.0f : 1.0f;
        NO_CORNERS(corners);
        corners[0] += SCREEN_Y16((radar_center_y + radar_frame_half_height * sy) * 16.0f);
        corners[0] += SCREEN_X(radar_center_x + radar_frame_half_width * sx);
        corners[1] += SCREEN_Y16(radar_center_y * 16.0f);
        corners[1] += SCREEN_X(radar_center_x + radar_frame_half_width * sx);
        corners[2] += SCREEN_Y16((radar_center_y + radar_frame_half_height * sy) * 16.0f);
        corners[2] += SCREEN_X(radar_center_x);
        corners[3] += SCREEN_Y16(radar_center_y * 16.0f);
        corners[3] += SCREEN_X(radar_center_x);
        draw_quad(corners, uv, colours, texture, 1);
    }
    texture = get_effect_tex(marker_texture);
    uv[0] = marker_uv0;
    uv[1] = marker_uv1;
    uv[2] = marker_uv2;
    uv[3] = marker_uv3;
    /* its marks for the rockets, which blink while one attacks */
    for (k = 0; k < CANNON_ROCKETS; k++) {
        float angle, radius;
        if (vars->rockets[k]) {
            if ((signed char)vars->rockets[k]->state >= 0 /* it is there */) {
                if (vars->rockets[k]->state == ROCKET_ATTACKS) {
                    if (batalia_frame_count & 0x10) {
                        SET_FOUR(colours, marker_blink_colour);
                    } else {
                        SET_FOUR(colours, 0x60000000);
                    }
                } else {
                    SET_FOUR(colours, rocket_marker_colour);
                }
                angle = FastSubRots(
                    fast_atan2(vars->rockets[k]->pos.x - moby->pos.x, vars->rockets[k]->pos.y - moby->pos.y),
                    moby->rot.z);
                radius = fast_vec_dist(&vars->rockets[k]->pos, &moby->pos) * radar_distance_scale;
                sign = gCheats[CHEAT_MIRRORED_LEVELS] ? -1 : 1;
                offset[0] = (float)-sign * FastSin(angle) * radius;
                offset[1] = -FastCos(angle) * radius;
                NO_CORNERS(corners);
                corners[0] += SCREEN_Y16((radar_center_y + rocket_marker_half_height) * 16.0f + offset[1]);
                corners[0] += SCREEN_X16((radar_center_x + rocket_marker_half_width) * 16.0f + offset[0]);
                corners[1] += SCREEN_Y16((radar_center_y - rocket_marker_half_height) * 16.0f + offset[1]);
                corners[1] += SCREEN_X16((radar_center_x + rocket_marker_half_width) * 16.0f + offset[0]);
                corners[2] += SCREEN_Y16((radar_center_y + rocket_marker_half_height) * 16.0f + offset[1]);
                corners[2] += SCREEN_X16((radar_center_x - rocket_marker_half_width) * 16.0f + offset[0]);
                corners[3] += SCREEN_Y16((radar_center_y - rocket_marker_half_height) * 16.0f + offset[1]);
                corners[3] += SCREEN_X16((radar_center_x - rocket_marker_half_width) * 16.0f + offset[0]);
                draw_quad(corners, uv, colours, texture, 1);
            } else
                vars->rockets[k] = 0;
        }
    }
    ships = vars->ships;
    /* and for the ships. BUG: with mirrored levels these are not mirrored, unlike the rockets. */
    for (n = 0; n < CANNON_SHIPS; n++) {
        float angle, radius;
        if (((Moby *)batalia_mobys_r)[*ships].state < MOBY_GONE - 1 /* it is there */) {
            SET_FOUR(colours, ship_marker_colour);
            angle = FastSubRots(fast_atan2(((Moby *)batalia_mobys_r)[*ships].pos.x - moby->pos.x,
                                           ((Moby *)batalia_mobys_r)[*ships].pos.y - moby->pos.y),
                                moby->rot.z);
            radius = fast_vec_dist(&((Moby *)batalia_mobys_r)[*ships].pos, &moby->pos) * radar_distance_scale;
            offset[0] = -FastSin(angle) * radius;
            offset[1] = -FastCos(angle) * radius;
            NO_CORNERS(corners);
            corners[0] += SCREEN_Y16((radar_center_y + ship_marker_half_height) * 16.0f + offset[1]);
            corners[0] += SCREEN_X16((radar_center_x + ship_marker_half_width) * 16.0f + offset[0]);
            corners[1] += SCREEN_Y16((radar_center_y - ship_marker_half_height) * 16.0f + offset[1]);
            corners[1] += SCREEN_X16((radar_center_x + ship_marker_half_width) * 16.0f + offset[0]);
            corners[2] += SCREEN_Y16((radar_center_y + ship_marker_half_height) * 16.0f + offset[1]);
            corners[2] += SCREEN_X16((radar_center_x - ship_marker_half_width) * 16.0f + offset[0]);
            corners[3] += SCREEN_Y16((radar_center_y - ship_marker_half_height) * 16.0f + offset[1]);
            corners[3] += SCREEN_X16((radar_center_x - ship_marker_half_width) * 16.0f + offset[0]);
            draw_quad(corners, uv, colours, texture, 1);
        }
        ships++;
    }
    /* The health at the bottom left: the frame again, and a dial of 32 slices, from red over yellow to green. */
    uv[0] = frame_uv0;
    uv[1] = frame_uv1;
    uv[2] = frame_uv2;
    uv[3] = frame_uv3;
    SET_FOUR(colours, frame_colour);
    texture = get_effect_tex(frame_texture_offset + 40);
    for (i = 0; i < 4; i++) {
        sx = (i & 1) ? -1.0f : 1.0f;
        sy = (i >= 2) ? -1.0f : 1.0f;
        NO_CORNERS(corners);
        corners[0] += SCREEN_Y16((dial_center_y + dial_frame_half_height * sy) * 16.0f);
        corners[0] += SCREEN_X(dial_center_x + dial_frame_half_width * sx);
        corners[1] += SCREEN_Y16(dial_center_y * 16.0f);
        corners[1] += SCREEN_X(dial_center_x + dial_frame_half_width * sx);
        corners[2] += SCREEN_Y16((dial_center_y + dial_frame_half_height * sy) * 16.0f);
        corners[2] += SCREEN_X(dial_center_x);
        corners[3] += SCREEN_Y16(dial_center_y * 16.0f);
        corners[3] += SCREEN_X(dial_center_x);
        draw_quad(corners, uv, colours, texture, 1);
    }
    texture = get_effect_tex(marker_texture);
    uv[0] = health_dial_uv0;
    uv[1] = health_dial_uv1;
    uv[2] = health_dial_uv2;
    uv[3] = health_dial_uv3;
    if ((float)vars->health > CANNON_HEALTH / 2.0f)
        colour = FastTweenColor(0x6000FFFF, 0x6000FF00,
                                ((float)vars->health - CANNON_HEALTH / 2.0f) / (CANNON_HEALTH / 2.0f));
    else
        colour = FastTweenColor(0x600000FF, 0x6000FFFF, (float)vars->health / (CANNON_HEALTH / 2.0f));
    segments = truncate_float_to_s32_r((1.0f - (float)vars->health / (float)CANNON_HEALTH) * 32.0f);
    for (j = 0; j < 32; j++) {
        float angle, next_angle;
        if (j >= segments) {
            SET_FOUR(colours, colour);
        } else {
            SET_FOUR(colours, (colour & 0xFFFFFF) + 0x20000000);
        }
        angle = FastNormalizeAngle((float)j * DIAL_STEP);
        next_angle = FastAddRots(angle, DIAL_STEP);
        x = truncate_float_to_s32_r(health_dial_radius_x * FastSin(angle));
        y = truncate_float_to_s32_r(health_dial_radius_y * -FastCos(angle));
        next_x = truncate_float_to_s32_r(health_dial_radius_x * FastSin(next_angle));
        next_y = truncate_float_to_s32_r(health_dial_radius_y * -FastCos(next_angle));
        NO_CORNERS(corners);
        corners[0] += SCREEN_Y16((dial_center_y + (float)next_y) * 16.0f);
        corners[0] += SCREEN_X(dial_center_x + (float)next_x);
        corners[1] += SCREEN_Y16(dial_center_y * 16.0f);
        corners[1] += SCREEN_X(dial_center_x);
        corners[2] += SCREEN_Y16((dial_center_y + (float)y) * 16.0f);
        corners[2] += SCREEN_X(dial_center_x + (float)x);
        corners[3] += SCREEN_Y16(dial_center_y * 16.0f);
        corners[3] += SCREEN_X(dial_center_x);
        draw_quad(corners, uv, colours, texture, 1);
    }
    /* The sights in the middle: two crosses, one turns with the cannon and one with its barrels. They go from green
       over yellow to red while a rocket is in them. */
    if (scale_ticks(15) < vars->lock_timer) {
        colour = FastTweenColor(0x5000FFFF, 0x500000FF,
                                IntToFloat(vars->lock_timer - scale_ticks(15)) / (float)scale_ticks(15));
    } else {
        colour = FastTweenColor(0x5000FF00, 0x5000FFFF, IntToFloat(vars->lock_timer) / (float)scale_ticks(15));
    }
    uv[0] = needle_uv0;
    uv[1] = needle_uv1;
    uv[2] = needle_uv2;
    uv[3] = needle_uv3;
    SET_FOUR(colours, colour);
    NO_CORNERS(corners);
    angle = FastNormalizeAngle(FastAddRots(moby->rot.z * 4.0f, 0.0f));
    corners[0] += SCREEN_Y16(FastSin(angle) * needle_radius_y * 16.0f);
    corners[0] += SCREEN_X16(FastCos(angle) * needle_radius_x * 16.0f);
    angle = FastNormalizeAngle(FastAddRots(moby->rot.z * 4.0f, DEG(90)));
    corners[1] += SCREEN_Y16(FastSin(angle) * needle_radius_y * 16.0f);
    corners[1] += SCREEN_X16(FastCos(angle) * needle_radius_x * 16.0f);
    angle = FastNormalizeAngle(FastAddRots(moby->rot.z * 4.0f, -DEG(90)));
    corners[2] += SCREEN_Y16(FastSin(angle) * needle_radius_y * 16.0f);
    corners[2] += SCREEN_X16(FastCos(angle) * needle_radius_x * 16.0f);
    angle = FastNormalizeAngle(FastAddRots(moby->rot.z * 4.0f, DEG(180)));
    corners[3] += SCREEN_Y16(FastSin(angle) * needle_radius_y * 16.0f);
    corners[3] += SCREEN_X16(FastCos(angle) * needle_radius_x * 16.0f);
    draw_quad(corners, uv, colours, get_effect_tex(yaw_needle_texture), 1);
    NO_CORNERS(corners);
    angle = FastNormalizeAngle(FastAddRots(moby->rot.y * 8.0f, 0.0f));
    corners[0] += SCREEN_Y16(FastSin(angle) * needle_radius_y * 16.0f);
    corners[0] += SCREEN_X16(FastCos(angle) * needle_radius_x * 16.0f);
    angle = FastNormalizeAngle(FastAddRots(moby->rot.y * 8.0f, DEG(90)));
    corners[1] += SCREEN_Y16(FastSin(angle) * needle_radius_y * 16.0f);
    corners[1] += SCREEN_X16(FastCos(angle) * needle_radius_x * 16.0f);
    angle = FastNormalizeAngle(FastAddRots(moby->rot.y * 8.0f, -DEG(90)));
    corners[2] += SCREEN_Y16(FastSin(angle) * needle_radius_y * 16.0f);
    corners[2] += SCREEN_X16(FastCos(angle) * needle_radius_x * 16.0f);
    angle = FastNormalizeAngle(FastAddRots(moby->rot.y * 8.0f, DEG(180)));
    corners[3] += SCREEN_Y16(FastSin(angle) * needle_radius_y * 16.0f);
    corners[3] += SCREEN_X16(FastCos(angle) * needle_radius_x * 16.0f);
    draw_quad(corners, uv, colours, get_effect_tex(pitch_needle_texture), 1);
}
extern char batalia_camera_pos[]; /* CameraSystem.pos of the level */

/* The first of the rockets that is less than 4 degrees off the way the cannon points, seen from the camera; 0 for
   none. The cannon aims for the player: its shot then follows this rocket. */
int find_batalia_cannon_aim_target(Moby *moby) {
    float aim[4];
    float way[4];
    int *rockets = (int *)((BataliaCannonVars *)moby->pvars)->rockets;
    int i;
    for (i = 0; i < CANNON_ROCKETS; i++) {
        if (rockets[i] != 0) {
            float cos_angle;
            BuildSphericalOffset(aim, 1.0f, moby->rot.z, -moby->rot.y);
            FastVecSub(way, &((Moby *)rockets[i])->pos, batalia_camera_pos);
            vec_scale_to_length(way, way, 1.0f);
            cos_angle = FastVecDot(way, aim);
            if (FastCos(DEG(4)) < cos_angle)
                return rockets[i];
        }
    }
    return 0;
}

extern unsigned char saved_mission_state_r[][16] __asm__("D_0014C150");
#define CANNON_MISSION_DONE(moby) (saved_mission_state_r[g_current_level_index_r][moby->mission] == MISSION_DONE)
extern int aim_is_inverted MACRO_ADDR; /* the option that turns up and down round for aiming */
extern int g_current_level_index_r __asm__("D_0015EE84") MACRO_ADDR;
extern float frame_scale MACRO_ADDR;
extern float g_frame_time_r __asm__("D_0015EE6C") MACRO_ADDR;
extern float g_frame_time_sq_r __asm__("D_0015EE70") MACRO_ADDR;
extern CameraSystem l08_camera;
/* Places from the middle of the cannon, each a Vec4 */
extern short dismount_offset SDATA(batalia_cannon_dismount_offset_gp);
extern short left_gun_offset SDATA(batalia_cannon_left_gun_offset_gp);
extern short right_gun_offset SDATA(batalia_cannon_right_gun_offset_gp);
extern short left_muzzle_offset SDATA(batalia_cannon_left_muzzle_offset_gp);
extern short right_muzzle_offset SDATA(batalia_cannon_right_muzzle_offset_gp);
extern short camera_offset SDATA(batalia_cannon_camera_offset_gp);
extern short hatch_offset SDATA(batalia_cannon_visual_offset_gp);
/* How fast it turns, in degrees and seconds */
extern float max_yaw_rate SDATA(batalia_cannon_max_yaw_rate_gp);
extern float max_pitch_rate SDATA(batalia_cannon_max_pitch_rate_gp);
extern float yaw_acceleration SDATA(batalia_cannon_yaw_acceleration_gp);
extern float pitch_acceleration SDATA(batalia_cannon_pitch_acceleration_gp);
extern float yaw_deceleration SDATA(batalia_cannon_yaw_deceleration_gp);
extern float pitch_deceleration SDATA(batalia_cannon_pitch_deceleration_gp);
extern float rocket_speed SDATA(batalia_cannon_rocket_speed_gp);


/* The two buttons of the pad */
typedef struct PadButtons {
    u8 pad_00[9728];
    s32 held; /* 0x2600 PadState.held */
    s32 pressed; /* 0x2604 */
} PadButtons;

extern PadButtons pad_globals_base;

/* Moby.state */
enum CannonState {
    CANNON_STARTS = 0,
    CANNON_IS_EMPTY = 4,
    CANNON_IS_USED = 5,
    CANNON_IS_REMOVED = 6 /* nothing found sets it */
};

/* Moby.command of the cannon */
#define CANNON_HERO_IS_IN 1
#define CANNON_HERO_LEFT 2 /* until they are 1 away from it */

#define GUN_ANIM_RESTS 0
#define GUN_ANIM_FIRES 1

/* Update of the big cannon of the walled city. The hero gets in through the plumber (request_batalia_cannon_mount),
   or once the mission is done, by standing in it. Inside, the stick aims, Circle fires the two barrels in turn, and
   the shots follow a rocket that is in the sights.
   When no rocket is on its way out, the cannon has the ship that is nearest to the middle of the picture fire one.
   With every ship that is gone that comes sooner and the rockets are faster. Without health the hero is thrown out
   to try again; without ships they have won.
   KEPT: numbers of ships read through an address counted by hand; the same code twice for the two barrels and guns. */
void batalia_cannon_update(Moby *moby) {
    float position[4], offset[4], offset2[4], direction[4], muzzle[4], scatter[4], random_vec[4];
    BataliaCannonVars *vars = (BataliaCannonVars *)moby->pvars;
    int i, aim_target, can_attack, ships_gone, nearest, min_life;
    Moby **rocket;
    float yaw, pitch, magnitude, best_angle;
    qcopy(position, &moby->pos);
    position[2] += 0.4f;
    if (FastDecTimer(&vars->mount_timer) && moby->command == CANNON_HERO_IS_IN) {
        qcopy(g_hero.motion.pos.f, position);
        qcopy(g_hero.motion.rot.f, &moby->rot);
        offset[0] = FastCos(g_hero.motion.rot.f[2]) * -0.7f;
        offset[1] = FastSin(g_hero.motion.rot.f[2]) * -0.7f;
        offset[2] = 0.0f;
        FastVecAdd(g_hero.motion.pos.f, g_hero.motion.pos.f, offset);
        FastMemZero16((char *)&g_hero.motion.velocity, 144);
        if (vars->health == 0) {
            Moby *plumber;
            moby->rot.y = 0.0f;
            moby->command = CANNON_HERO_LEFT;
            pose_camera_end(0);
            moby->state = CANNON_IS_EMPTY;
            plumber = (Moby *)(batalia_mobys_r + (vars->plumber << 8));
            qcopy(direction, &plumber->rot);
            direction[2] = FastAddRots(direction[2], DEG(180));
            vec_scale_to_length(offset2, &plumber->rot_row0, 2.5f);
            FastVecAdd(offset2, offset2, &plumber->pos);
            place_hero(offset2, direction, HERO_STATE_IDLE, 1);
            tell_plumber_result((char *)plumber, PLUMBER_HERO_LOST);
            return;
        }
        if (!CANNON_MISSION_DONE(moby) && (g_hero.ship_flags & SHIP_IS_LEFT))
            count_hero_death();
        if (((pad_globals_base.pressed & PAD_TRIANGLE) || (g_hero.ship_flags & SHIP_IS_LEFT)) &&
            CANNON_MISSION_DONE(moby)) {
            g_hero.ship_flags = 0;
            Hero_TryMoveStateL08(HERO_STATE_IDLE, 1);
            moby->command = CANNON_HERO_LEFT;
            moby->rot.y = 0.0f;
            euler_rotation_basis(&moby->rot_row0, &moby->rot);
            clear_u64_value(direction);
            direction[2] = moby->rot.z;
            transform_vector_by_basis(offset2, &dismount_offset, &moby->rot_row0);
            FastVecAdd(offset2, offset2, &moby->pos);
            place_hero(offset2, direction, HERO_STATE_IDLE, 1);
            pose_camera_end(0);
            g_hero.motion.rot.f[2] = FastAddRots(g_hero.motion.rot.f[2], DEG(180));
            moby->state = CANNON_IS_EMPTY;
        } else {
            int *indices;
            int count;
            if (moby->state != CANNON_IS_USED) {
                vars->camera_timer = 2;
                pose_camera_start(&moby->pos, &moby->rot, 1, 0, 0);
            }
            moby->state = CANNON_IS_USED;
            {
                int waiting = SHIP_PATROLS, activated = SHIP_GOES_TO_ATTACK;
                indices = vars->ships;
                for (count = 3; count >= 0; count--) {
                    if (((Moby *)batalia_mobys_r)[*indices].state == waiting)
                        ((Moby *)batalia_mobys_r)[*indices].state = activated;
                    indices++;
                }
            }
        }
    } else if (moby->command == CANNON_HERO_LEFT) {
        if (vec_distance_xy(position, &g_hero.moby->pos) > 1.0f) {
            moby->command = 0;
            vars->mount_timer = scale_ticks(60);
        }
    } else if (CANNON_MISSION_DONE(moby)) {
        if (vec_distance_xy(position, &g_hero.moby->pos) < 1.0f && g_hero.motion.pos.f[2] - moby->pos.z < 7.0f &&
            vars->mount_timer == 0 && vars->health > 0) {
            moby->command = CANNON_HERO_IS_IN;
            Hero_TryMoveStateL08(HERO_STATE_RIDE, 1);
        }
    }
    switch (moby->state) {
        case CANNON_STARTS: {
            Moby *hatch;
            int *indices;
            int count;
            moby->state = CANNON_IS_EMPTY;
            vars->health = CANNON_HEALTH;
            vars->rocket_speed = 10.0f;
            hatch = CreateMoby(MOBY_CLASS_CANNON_HATCH);
            vars->hatch = hatch;
            if (hatch) {
                qcopy(&hatch->pos, &moby->pos);
                qcopy(&hatch->rot, &moby->rot);
                hatch->draw_dist = 48;
                vars->hatch->visible = 1;
                vars->hatch->spawn_frame = moby->spawn_frame;
            }
            moby->rot.y = 0.0f;
            vars->fire_timer = scale_ticks(30);
            vars->mount_timer = 0;
            vars->pitch_speed = 0.0f;
            vars->yaw_speed = 0.0f;
            indices = (int *)&vars->rockets[7];
            count = 7;
            do {
                *indices-- = 0;
            } while (--count >= 0);
            vars->wave_timer = scale_ticks(180);
            vars->ship_timer = 0;
            vars->ship = 0;
            if (!CANNON_MISSION_DONE(moby))
                vars->hatch_angle = 0.0f;
            else
                vars->hatch_angle = DEG(90);
            break;
        }
        case CANNON_IS_USED:
            if (vars->health < 0)
                vars->health = 0;
            /* It takes up speed slower than it brakes. */
            offset2[0] = g_hero.stick_x;
            offset2[1] = aim_is_inverted ? g_hero.stick_y : -g_hero.stick_y;
            magnitude = vector_length_xy(offset2);
            if (magnitude > 1.0f)
                divide_vector_xyz(offset2, offset2, magnitude);
            yaw = max_yaw_rate * DEG_TO_RAD * g_frame_time_r * -offset2[0];
            pitch = -(max_pitch_rate * DEG_TO_RAD * g_frame_time_r) * offset2[1];
            if ((vars->yaw_speed >= 0.0f && vars->yaw_speed < yaw) ||
                (vars->yaw_speed <= 0.0f && yaw < vars->yaw_speed))
                ApproachValue(&vars->yaw_speed, yaw, yaw_acceleration * DEG_TO_RAD * g_frame_time_sq_r);
            else
                ApproachValue(&vars->yaw_speed, yaw, yaw_deceleration * DEG_TO_RAD * g_frame_time_sq_r);
            if ((vars->pitch_speed >= 0.0f && vars->pitch_speed < pitch) ||
                (vars->pitch_speed <= 0.0f && pitch < vars->pitch_speed))
                ApproachValue(&vars->pitch_speed, pitch, pitch_acceleration * DEG_TO_RAD * g_frame_time_sq_r);
            else
                ApproachValue(&vars->pitch_speed, pitch, pitch_deceleration * DEG_TO_RAD * g_frame_time_sq_r);
            moby->rot.z = FastAddRots(moby->rot.z, vars->yaw_speed);
            moby->rot.y = FastAddRots(moby->rot.y, vars->pitch_speed);
            if (moby->rot.y < -DEG(45))
                moby->rot.y = -DEG(45);
            else if (moby->rot.y > DEG(20))
                moby->rot.y = DEG(20);
            aim_target = find_batalia_cannon_aim_target((char *)moby);
            if (aim_target) {
                if (vars->lock_timer < scale_ticks(30))
                    vars->lock_timer++;
            } else if (vars->lock_timer)
                vars->lock_timer--;
            FastDecTimer(&vars->fire_timer);
            if ((pad_globals_base.held & PAD_CIRCLE) && vars->fire_timer == 0) {
                if (vars->barrel == 1) {
                    int count;
                    BuildSphericalOffset(direction, rocket_speed * g_frame_time_r, moby->rot.z, -moby->rot.y);
                    MobyBlendAnimation(vars->guns[0], GUN_ANIM_FIRES, 0, 0);
                    transform_vector_by_basis(muzzle, &left_muzzle_offset, &moby->rot_row0);
                    FastVecAdd(muzzle, &moby->pos, muzzle);
                    spawn_turret_shell(moby, muzzle, direction, aim_target);
                    Moby_PlaySound(0, 0, moby);
                    l08_camera.shake[0].amplitude = 0.03f;
                    l08_camera.shake[0].frames = scale_ticks(10);
                    l08_camera.shake[1].amplitude = 0.03f;
                    l08_camera.shake[1].frames = scale_ticks(7);
                    vars->barrel = 0;
                    vars->fire_timer = scale_ticks(20);
                    count = 4;
                    do {
                        *(long long *)random_vec = 0;
                        random_vec[0] = random_float_between(-1.0f, 1.0f);
                        random_vec[1] = random_float_between(-1.0f, 1.0f);
                        random_vec[2] = random_float_between(-1.0f, 1.0f);
                        *(long long *)scatter = *(long long *)random_vec;
                        vec_scale_to_length(scatter, scatter,
                                            FastVecLength(direction) * (frame_scale * -0.35000002f + 1.0f));
                        FastVecAdd(scatter, direction, scatter);
                        vec_scale_to_length(scatter, scatter,
                                            random_float_between(g_frame_time_r * 3.0f, g_frame_time_r * 6.0f));
                        min_life = scale_ticks(5);
                        spawn_fading_particle((char *)muzzle, (char *)scatter, 0x5F2F4F6F,
                                              random_int_between(min_life, scale_ticks(10)), 50000.0f);
                    } while (--count >= 0);
                    vec_scale_to_length(direction, direction, g_frame_time_r * 0.5f);
                    min_life = scale_ticks(4);
                    spawn_fading_particle((char *)muzzle, (char *)direction, 0x2F4F7F7F,
                                          random_int_between(min_life, scale_ticks(7)), 500000.0f);
                } else {
                    int count;
                    BuildSphericalOffset(direction, rocket_speed * g_frame_time_r, moby->rot.z, -moby->rot.y);
                    MobyBlendAnimation(vars->guns[1], GUN_ANIM_FIRES, 0, 0);
                    transform_vector_by_basis(muzzle, &right_muzzle_offset, &moby->rot_row0);
                    FastVecAdd(muzzle, &moby->pos, muzzle);
                    spawn_turret_shell(moby, muzzle, direction, find_batalia_cannon_aim_target((char *)moby));
                    Moby_PlaySound(0, 0, moby);
                    l08_camera.shake[0].amplitude = 0.03f;
                    l08_camera.shake[0].frames = scale_ticks(10);
                    l08_camera.shake[1].amplitude = 0.03f;
                    l08_camera.shake[1].frames = scale_ticks(7);
                    vars->barrel = 1;
                    vars->fire_timer = scale_ticks(20);
                    count = 4;
                    do {
                        *(long long *)random_vec = 0;
                        random_vec[0] = random_float_between(-1.0f, 1.0f);
                        random_vec[1] = random_float_between(-1.0f, 1.0f);
                        random_vec[2] = random_float_between(-1.0f, 1.0f);
                        *(long long *)scatter = *(long long *)random_vec;
                        vec_scale_to_length(scatter, scatter,
                                            FastVecLength(direction) * (frame_scale * -0.35000002f + 1.0f));
                        FastVecAdd(scatter, direction, scatter);
                        vec_scale_to_length(scatter, scatter,
                                            random_float_between(g_frame_time_r * 3.0f, g_frame_time_r * 6.0f));
                        min_life = scale_ticks(5);
                        spawn_fading_particle((char *)muzzle, (char *)scatter, 0x5F2F4F6F,
                                              random_int_between(min_life, scale_ticks(10)), 50000.0f);
                    } while (--count >= 0);
                    vec_scale_to_length(direction, direction, g_frame_time_r * 0.5f);
                    min_life = scale_ticks(4);
                    spawn_fading_particle((char *)muzzle, (char *)direction, 0x2F4F7F7F,
                                          random_int_between(min_life, scale_ticks(7)), 500000.0f);
                }
            }
            if (FastDecTimer(&vars->camera_timer)) {
                snap_scripted_camera_to_pose();
                transform_vector_by_basis(direction, &camera_offset, &moby->rot_row0);
                FastVecAdd(direction, direction, &moby->pos);
                set_camera_position(direction);
                set_camera_rotation(&moby->rot);
            }
            AddDrawCallback(draw_batalia_cannon_hud, moby);
            if (FastDecTimer(&vars->wave_timer)) {
                int count;
                ships_gone = 0;
                can_attack = 1;
                rocket = vars->rockets;
                count = 7;
                do {
                    if (*rocket && (signed char)(*rocket)->state >= 0)
                        can_attack = (*rocket)->state == ROCKET_ATTACKS ? can_attack : 0;
                    rocket++;
                } while (--count >= 0);
                if (can_attack) {
                    int cutoff = -1;
                    int *indices = vars->ships;
                    int *walk = indices;
                    count = 3;
                    do {
                        Moby *ship;
                        ship = (Moby *)((*walk << 8) + (unsigned int)batalia_mobys_r);
                        if ((signed char)ship->state <= cutoff)
                            ships_gone++;
                        walk++;
                    } while (--count >= 0);
                    switch (ships_gone) {
                        case 0:
                            vars->rocket_speed = 10.0f;
                            vars->wave_timer = scale_ticks(285);
                            break;
                        case 1:
                            vars->rocket_speed = 12.5f;
                            vars->wave_timer = scale_ticks(240);
                            break;
                        case 2:
                            vars->rocket_speed = 15.0f;
                            vars->wave_timer = scale_ticks(195);
                            break;
                        case 3:
                            vars->rocket_speed = 17.5f;
                            vars->wave_timer = scale_ticks(150);
                            break;
                        case CANNON_SHIPS:
                            if (!CANNON_MISSION_DONE(moby)) {
                                Moby *plumber;
                                moby->rot.y = 0.0f;
                                moby->command = CANNON_HERO_LEFT;
                                pose_camera_end(0);
                                moby->state = CANNON_IS_EMPTY;
                                plumber = (Moby *)(batalia_mobys_r + (vars->plumber << 8));
                                qcopy(muzzle, &plumber->rot);
                                muzzle[2] = FastAddRots(muzzle[2], DEG(180));
                                vec_scale_to_length(direction, &plumber->rot_row0, 2.5f);
                                FastVecAdd(direction, direction, &plumber->pos);
                                place_hero(direction, muzzle, HERO_STATE_IDLE, 1);
                                tell_plumber_result((char *)plumber, PLUMBER_HERO_WON);
                                vars->hatch_angle = DEG(90);
                                return;
                            }
                            break;
                    }
                    if (fast_dec_byte_timer(&vars->ship_timer) ||
                        (signed char)((Moby *)batalia_mobys_r)[*(int *)((unsigned int)indices + (vars->ship << 2))]
                                .state < 0) {
                        vars->ship_timer = 1;
                        best_angle = DEG(180);
                        nearest = -1;
                        for (i = 0; i < CANNON_SHIPS; i++) {
                            Moby *ship;
                            ship = (Moby *)(batalia_mobys_r + (indices[i] << 8));
                            if (FastDiffRots(fast_atan2(ship->pos.x - g_hero.motion.pos.f[0],
                                                        ship->pos.y - g_hero.motion.pos.f[1]),
                                             g_hero.motion.rot.f[2]) < best_angle &&
                                ship->state < MOBY_GONE - 1) {
                                nearest = i;
                                best_angle = FastDiffRots(fast_atan2(ship->pos.x - g_hero.motion.pos.f[0],
                                                                     ship->pos.y - g_hero.motion.pos.f[1]),
                                                          g_hero.motion.rot.f[2]);
                            }
                        }
                        vars->ship = nearest;
                    }
                    ((Moby *)batalia_mobys_r)[*(int *)((unsigned int)indices + (vars->ship << 2))].command =
                        1; /* fire */
                }
            }
            break;
        case CANNON_IS_EMPTY:
            break;
        case CANNON_IS_REMOVED:
            DeleteMoby(vars->guns[0]);
            DeleteMoby(vars->guns[1]);
            DeleteMoby(moby);
            return;
    }
    if (vars->guns[0] == 0) {
        Moby *new_gun;
        new_gun = CreateMoby(MOBY_CLASS_CANNON_GUN);
        vars->guns[0] = new_gun;
        if (new_gun) {
            new_gun->update_dist = 255;
            vars->guns[0]->draw_dist = 126;
            vars->guns[0]->visible = 1;
            vars->guns[0]->spawn_frame = moby->spawn_frame;
            transform_vector_by_basis(offset2, &left_gun_offset, &moby->rot_row0);
            FastVecAdd(offset2, &moby->pos, offset2);
            {
                Moby *gun = vars->guns[0];
                qcopy(&gun->pos, offset2);
                qcopy(&gun->rot, &moby->rot);
                moby_build_matrix(gun);
            }
        }
    } else {
        transform_vector_by_basis(offset2, &left_gun_offset, &moby->rot_row0);
        FastVecAdd(offset2, &moby->pos, offset2);
        {
            Moby *gun = vars->guns[0];
            qcopy(&gun->pos, offset2);
            qcopy(&gun->rot, &moby->rot);
            if ((gun->anim_flags & MOBY_ANIM_LOOPED) && gun->next_seq == GUN_ANIM_FIRES)
                MobyBlendAnimation(gun, GUN_ANIM_RESTS, 0, 0);
        }
    }

    if (vars->guns[1] == 0) {
        Moby *new_gun;
        new_gun = CreateMoby(MOBY_CLASS_CANNON_GUN);
        vars->guns[1] = new_gun;
        if (new_gun) {
            new_gun->update_dist = 255;
            vars->guns[1]->draw_dist = 126;
            vars->guns[1]->visible = 1;
            vars->guns[1]->spawn_frame = moby->spawn_frame;
            transform_vector_by_basis(offset2, &right_gun_offset, &moby->rot_row0);
            FastVecAdd(offset2, &moby->pos, offset2);
            {
                Moby *gun = vars->guns[1];
                qcopy(&gun->pos, offset2);
                qcopy(&gun->rot, &moby->rot);
                moby_build_matrix(gun);
            }
        }
    } else {
        transform_vector_by_basis(offset2, &right_gun_offset, &moby->rot_row0);
        FastVecAdd(offset2, &moby->pos, offset2);
        {
            Moby *gun = vars->guns[1];
            qcopy(&gun->pos, offset2);
            qcopy(&gun->rot, &moby->rot);
            if ((gun->anim_flags & MOBY_ANIM_LOOPED) && gun->next_seq == GUN_ANIM_FIRES)
                MobyBlendAnimation(gun, GUN_ANIM_RESTS, 0, 0);
        }
    }

    if (vars->hatch) {
        transform_vector_by_basis(offset2, &hatch_offset, &moby->rot_row0);
        FastVecAdd(&vars->hatch->pos, offset2, &moby->pos);
        {
            Moby *hatch = vars->hatch;
            qcopy(&hatch->rot, &moby->rot);
            vars->hatch->rot.y = FastAddRots(hatch->rot.y, vars->hatch_angle);
        }
        moby_build_matrix(vars->hatch);
    }
}

/* Puts the hero into the cannon. The plumber calls it. */
void request_batalia_cannon_mount(char *cannon) {
    ((Moby *)cannon)->command = CANNON_HERO_IS_IN;
    Hero_TryMoveStateL08(HERO_STATE_RIDE, 1);
}

/* ---- Parts of the ships ---- */

/* Variables of a part that has come off */
typedef struct FallingPartVars {
    float velocity[4]; /* 0x00 per frame */
    float spin_x; /* 0x10 per frame */
    float spin_y; /* 0x14 */
    int life; /* 0x18 frames; nothing here reads it */
} FallingPartVars;

/* Moby.state of a part */
enum ShipPartState {
    PART_HANGS = 0, /* on its ship, which moves it */
    PART_COMES_OFF = SHIP_PART_FALLS,
    PART_FALLS = 2, /* with a trail of smoke */
    PART_SINKS = 3 /* it went through the water */
};

#define WATER_LEVEL 15.2f

typedef struct TwoColours {
    int v[2];
} TwoColours;


extern void PartType11Spawn_v(void *, void *, int, int, int, int, int, int, float, float) __asm__("func_L00_0026B890");

extern int truncate_float_to_s32(float);

extern float g_frame_time MACRO_ADDR;
extern float g_frame_time_sq MACRO_ADDR;
extern TwoColours falling_debris_smoke_choices;
extern int falling_debris_burst_particle_count SDATA(falling_debris_burst_particle_count);
extern int l08_falling_debris_burst_initial_particle_word SDATA(l08_falling_debris_burst_initial_particle_word);
extern int l08_falling_debris_burst_second_particle_word SDATA(l08_falling_debris_burst_second_particle_word);
extern float falling_debris_burst_primary_vertical_scale SDATA(falling_debris_burst_primary_vertical_scale);
extern float falling_debris_burst_secondary_vertical_scale SDATA(falling_debris_burst_secondary_vertical_scale);
extern float falling_debris_burst_primary_planar_scale SDATA(falling_debris_burst_primary_planar_scale);
extern float falling_debris_burst_secondary_planar_scale SDATA(falling_debris_burst_secondary_planar_scale);
extern int falling_debris_burst_frame_count_random_min SDATA(falling_debris_burst_frame_count_random_min);
extern int falling_debris_burst_secondary_frame_count_random_min
    SDATA(falling_debris_burst_secondary_frame_count_random_min);
extern int falling_debris_burst_tertiary_frame_count_random_min
    SDATA(falling_debris_burst_tertiary_frame_count_random_min);
extern float falling_debris_burst_primary_vector_w SDATA(falling_debris_burst_primary_vector_w);
extern float falling_debris_burst_secondary_vector_w SDATA(falling_debris_burst_secondary_vector_w);

/* Update of the parts of the gunships. When a part comes off it falls, turning and with smoke behind it, makes a
   splash of 50 drops in the water and is deleted at the edge of the level.
   BUG: the splash sets only the upward speed of a drop and adds to the sideways ones, which nothing has set to 0,
   so the drops of one splash get faster. */
void gunship_part_update(Moby *moby) {
    FallingPartVars *vars = (FallingPartVars *)moby->pvars;
    float velocity[4];
    TwoColours colours;
    float velocity_end[4];
    float pos[4];
    int i;

    switch (moby->state) {
        case PART_COMES_OFF:
            vars->spin_x = random_float_between(-(g_frame_time * DEG(90)), g_frame_time * DEG(90));
            vars->spin_y = random_float_between(-(g_frame_time * DEG(90)), g_frame_time * DEG(90));
            vars->life = (int)random_float_between((float)scale_ticks(90), (float)scale_ticks(150));
            moby->state = PART_FALLS;
            /* fall through */
        case PART_FALLS:
            vars->velocity[2] -= g_frame_time_sq * 10.8f * 0.5f;
            FastVecAdd(&moby->pos, &moby->pos, vars);
            moby->rot.x = FastAddRots(moby->rot.x, vars->spin_x);
            moby->rot.y = FastAddRots(moby->rot.y, vars->spin_y);
            if (moby->pos.x < 8.0f || moby->pos.y < 8.0f || moby->pos.x > 500.0f || moby->pos.y > 500.0f ||
                moby->pos.z > 500.0f) {
                DeleteMoby(moby);
                return;
            }
            if (random_integer_below(3) == 0) {
                int *colour;
                int life;
                int fade;
                clear_u64_value(velocity);
                colours = falling_debris_smoke_choices;
                colour = &colours.v[random_integer_below(2)];
                {
                    int min = scale_ticks(15), max = scale_ticks(20);
                    life = random_int_between(min, max);
                }
                {
                    int min = scale_ticks(25);
                    fade = random_int_between(min, scale_ticks(30));
                }
                PartType11Spawn_v(&moby->pos, velocity, 0x2F3F3F7F, *colour, life, fade, 0, 0, 400000.0f,
                                  random_float_between(8.0f, 16.0f) * g_frame_time);
            }
            if (moby->pos.z < WATER_LEVEL) {
                for (i = 0; i < falling_debris_burst_particle_count; i++) {
                    float angle = random_angle_radians();
                    int in_ticks;
                    int mid_ticks;
                    int out_ticks;
                    qcopy(pos, &moby->pos);
                    pos[0] += random_float_between(-3.0f, 3.0f);
                    pos[1] += random_float_between(-3.0f, 3.0f);
                    velocity[2] = falling_debris_burst_primary_vertical_scale * g_frame_time;
                    velocity[0] += FastCos(angle) * falling_debris_burst_primary_planar_scale;
                    velocity[1] += FastSin(angle) * falling_debris_burst_primary_planar_scale;
                    velocity_end[2] = falling_debris_burst_secondary_vertical_scale * g_frame_time;
                    velocity_end[0] += FastCos(angle) * falling_debris_burst_secondary_planar_scale;
                    velocity_end[1] += FastSin(angle) * falling_debris_burst_secondary_planar_scale;
                    velocity[3] = falling_debris_burst_primary_vector_w;
                    velocity_end[3] = falling_debris_burst_secondary_vector_w;
                    in_ticks = truncate_float_to_s32(scale_by_frame_scale_sq(
                        random_float_between((float)falling_debris_burst_frame_count_random_min,
                                             (float)(falling_debris_burst_frame_count_random_min * 2))));
                    mid_ticks = truncate_float_to_s32(scale_by_frame_scale_sq(
                        random_float_between((float)falling_debris_burst_secondary_frame_count_random_min,
                                             (float)(falling_debris_burst_secondary_frame_count_random_min * 2))));
                    out_ticks = truncate_float_to_s32(scale_by_frame_scale_sq(
                        random_float_between((float)falling_debris_burst_tertiary_frame_count_random_min,
                                             (float)(falling_debris_burst_tertiary_frame_count_random_min * 2))));
                    PartType02Spawn(pos, velocity, velocity_end, l08_falling_debris_burst_initial_particle_word,
                                    l08_falling_debris_burst_second_particle_word, in_ticks, mid_ticks, out_ticks, -1);
                }
                moby->state = PART_SINKS;
            }
            break;
        case PART_SINKS:
            vars->velocity[2] -= g_frame_time_sq * 10.8f * 0.5f;
            FastVecAdd(&moby->pos, &moby->pos, vars);
            moby->rot.x = FastAddRots(moby->rot.x, vars->spin_x);
            moby->rot.y = FastAddRots(moby->rot.y, vars->spin_y);
            if (moby->pos.x < 8.0f || moby->pos.y < 8.0f || moby->pos.z < 8.0f || moby->pos.x > 500.0f ||
                moby->pos.y > 500.0f) {
                DeleteMoby(moby);
            }
            break;
    }
}

/* Makes a part of a ship and hangs it with its joint on a joint of the parent. The light on the hero gives its
   colour. */
void *spawn_gunship_part(void *parent_moby, int oclass, int joint, int parent_joint) {
    Moby *parent = parent_moby;
    Moby *part = CreateMoby(oclass);
    float part_pos[4], parent_pos[4];
    if (part != 0) {
        part->update_dist = 255;
        part->draw_dist = 255;
        part->visible = 1;
        part->flags |= MOBY_TAKES_HITS;
        part->spawn_frame = g_hero.moby->spawn_frame;
        qcopy(&part->rot, &parent->rot);
        moby_point_position(part, joint, part_pos);
        moby_point_position(parent, parent_joint, parent_pos);
        FastVecSub(&part->pos, parent_pos, part_pos);
        moby_build_matrix(part);
    }
    return part;
}

/* Builds the large gunship: a gun, two parts at its sides, three wheels with 8 pods each, and the body between the
   wheels. */
void spawn_gunship_parts(char *ship) {
    Moby *moby = (Moby *)ship;
    GunshipVars *vars = (GunshipVars *)moby->pvars;
    Moby *mirrored;
    Moby *second_wheel;
    Moby *third_wheel;
    s32 i;
    s32 side_joint = 3;

    vars->parts[0].moby = moby;
    vars->parts[0].parent = 0;
    vars->parts[0].joint = 0;
    vars->parts[0].parent_joint = 0;
    vars->parts[3].moby = spawn_gunship_part(moby, SHIP_PART_GUN, 0, 2);
    vars->parts[3].parent = moby;
    vars->parts[3].joint = 0;
    vars->parts[3].parent_joint = 2;
    vars->parts[1].moby = spawn_gunship_part(moby, SHIP_PART_450, 0, 3);
    vars->parts[1].parent = moby;
    vars->parts[1].joint = 0;
    vars->parts[1].parent_joint = side_joint;
    mirrored = spawn_gunship_part(moby, SHIP_PART_450, 0, 4);
    vars->parts[2].moby = mirrored;
    mirrored->flags |= MOBY_MIRRORED;
    vars->parts[2].parent = moby;
    vars->parts[2].joint = 0;
    vars->parts[2].parent_joint = 4;
    vars->parts[7].moby = spawn_gunship_part(moby, SHIP_PART_WHEEL, 0, 0);
    vars->parts[7].parent = moby;
    vars->parts[7].joint = 0;
    vars->parts[7].parent_joint = 0;
    second_wheel = spawn_gunship_part(moby, SHIP_PART_WHEEL, 1, 1);
    vars->parts[8].moby = second_wheel;
    vars->parts[8].parent = moby;
    vars->parts[8].joint = 1;
    vars->parts[8].parent_joint = 1;
    third_wheel = spawn_gunship_part(second_wheel, SHIP_PART_WHEEL, 1, 0);
    vars->parts[9].moby = third_wheel;
    vars->parts[9].joint = 1;
    vars->parts[9].parent_joint = 0;
    vars->parts[9].parent = vars->parts[8].moby;
    vars->parts[5].moby = spawn_gunship_part(third_wheel, SHIP_PART_445, 0, 0);
    vars->parts[5].joint = 0;
    vars->parts[5].parent_joint = 0;
    vars->parts[5].parent = vars->parts[9].moby;
    vars->parts[6].moby = spawn_gunship_part(vars->parts[7].moby, SHIP_PART_442, 1, 1);
    vars->parts[6].joint = 1;
    vars->parts[6].parent_joint = 1;
    vars->parts[6].parent = vars->parts[7].moby;
    vars->parts[4].moby = spawn_gunship_part(moby, SHIP_PART_441, 0, 0);
    vars->parts[4].parent = vars->parts[6].moby;
    vars->parts[4].joint = 0;
    vars->parts[4].parent_joint = 0;
    for (i = 0; i < WHEEL_PODS; i++) {
        int pod_joint = i + WHEEL_FIRST_POD_JOINT;
        vars->parts[10 + i].moby = spawn_gunship_part(vars->parts[7].moby, SHIP_PART_POD, 0, pod_joint);
        vars->parts[10 + i].parent = vars->parts[7].moby;
        vars->parts[10 + i].joint = 0;
        vars->parts[10 + i].parent_joint = pod_joint;
    }
    for (i = 0; i < WHEEL_PODS; i++) {
        int pod_joint = i + WHEEL_FIRST_POD_JOINT;
        vars->parts[18 + i].moby = spawn_gunship_part(vars->parts[8].moby, SHIP_PART_POD, 0, pod_joint);
        vars->parts[18 + i].parent = vars->parts[8].moby;
        vars->parts[18 + i].joint = 0;
        vars->parts[18 + i].parent_joint = pod_joint;
    }
    for (i = 0; i < WHEEL_PODS; i++) {
        int pod_joint = i + WHEEL_FIRST_POD_JOINT;
        vars->parts[26 + i].moby = spawn_gunship_part(vars->parts[9].moby, SHIP_PART_POD, 0, pod_joint);
        vars->parts[26 + i].parent = vars->parts[9].moby;
        vars->parts[26 + i].joint = 0;
        vars->parts[26 + i].parent_joint = pod_joint;
    }
}

extern float gunship_part_spin_speed_degrees_gp SDATA(gunship_part_spin_speed_degrees_gp);

/* Moves the parts of the large gunship with it: all look the same way, and each is put where its joint meets that
   of its parent. The wheels turn, the middle one the other way, and the gun aims at the hero. */
void update_gunship_parts(char *moby) {
    Moby *ship = (Moby *)moby;
    GunshipVars *vars = (GunshipVars *)ship->pvars;
    ShipPart *parts = vars->parts;
    float part_pos[4];
    float parent_pos[4];
    float way[4];
    Moby *gun;
    int i;

    for (i = 1; i < 34; i++) {
        Moby *part = vars->parts[i].moby;
        if (part != 0) {
            part->rot.z = ship->rot.z;
            moby_point_position(part, vars->parts[i].joint, part_pos);
            moby_point_position(vars->parts[i].parent, vars->parts[i].parent_joint, parent_pos);
            FastVecSub(way, parent_pos, part_pos);
            FastVecAdd(&part->pos, &part->pos, way);
        }
    }
    if (vars->parts[7].moby != 0) {
        vars->parts[7].moby->rot.x =
            FastAddRots(vars->parts[7].moby->rot.x, gunship_part_spin_speed_degrees_gp * DEG_TO_RAD * g_frame_time);
    }
    if (vars->parts[8].moby != 0) {
        vars->parts[8].moby->rot.x =
            FastAddRots(vars->parts[8].moby->rot.x, -(gunship_part_spin_speed_degrees_gp * DEG_TO_RAD * g_frame_time));
    }
    if (vars->parts[9].moby != 0) {
        vars->parts[9].moby->rot.x =
            FastAddRots(vars->parts[9].moby->rot.x, gunship_part_spin_speed_degrees_gp * DEG_TO_RAD * g_frame_time);
    }
    gun = vars->parts[3].moby;
    if (gun != 0) {
        Hero *hero = &g_hero;
        vars->parts[3].moby->rot.z = fast_atan2(hero->motion.pos.f[0] - gun->pos.x, hero->motion.pos.f[1] - gun->pos.y);
    }
    for (i = 1; i < 34; i++) {
        Moby *part = parts[i].moby;
        if (part != 0) {
            moby_build_matrix(part);
        }
    }
}

/* Looks for hits on the parts of the large gunship, and counts points: 1 for the body, 2 for a wheel, 4 for a pod;
   of all that are hit in one frame about the most. With each 8 points a pod comes off, the one that was hit or a
   random one; when there is none left the ship explodes. */
void process_gunship_part_hits(Moby *moby) {
    GunshipVars *vars = (GunshipVars *)moby->pvars;
    ShipPart *parts = vars->parts;
    ShipPart *part = parts;
    int i;
    int points = 0;
    int sound = -1;
    int hit_pod = 0;
    ShipPart *first;
    for (i = 0; i < 34; i++, part++) {
        Moby *m = part->moby;
        if (m != 0 && MobyGetHitMessage(m, HIT_FROM_MOBY, 0) != 0) {
            if (i < 7) {
                if (points <= 0) {
                    points = 1;
                    sound = 1;
                }
            } else if (i < 10) {
                if (points < 2) {
                    points = 2;
                    sound = 1;
                }
            } else {
                if (points < 4) {
                    points += 4;
                    hit_pod = i;
                    sound = 2;
                }
            }
            part->moby->hit_slot = MOBY_NO_HIT;
        }
    }
    vars->hits += points;
    if (vars->hits >= GUNSHIP_POD_HITS) {
        sound = 0;
        vars->hits = vars->hits % GUNSHIP_POD_HITS;
        if (hit_pod != 0) {
            ShipPart *pod;
            void *velocity;
            first = parts;
            pod = &first[hit_pod];
            velocity = pod->moby->pvars;
            spawn_small_explosion(moby, &pod->moby->pos, -1, 2.0f, 13.0f);
            FastVecSub(velocity, &pod->moby->pos, &vars->parts[hit_pod].parent->pos);
            vec_scale_to_length(velocity, velocity, g_frame_time * 10.0f);
            pod->moby->state = SHIP_PART_FALLS;
            pod->moby = 0;
            return;
        } else {
            int start = truncate_float_to_s32(random_float_between(0.0f, 23.0f));
            for (i = 0; i < 3 * WHEEL_PODS; i++) {
                int number = (i + start) % (3 * WHEEL_PODS) + 10;
                ShipPart *pod;
                first = parts;
                pod = &first[number];
                if (pod->moby != 0) {
                    void *velocity = pod->moby->pvars;
                    spawn_small_explosion(moby, &pod->moby->pos, -1, 2.0f, 13.0f);
                    FastVecSub(velocity, &pod->moby->pos, &vars->parts[number].parent->pos);
                    vec_scale_to_length(velocity, velocity, g_frame_time * 10.0f);
                    pod->moby->state = SHIP_PART_FALLS;
                    pod->moby = 0;
                    return;
                }
            }
            moby->state = SHIP_EXPLODES;
        }
    }
    if (sound >= 0)
        Moby_PlaySound(sound, 0, moby);
}
extern void spawn_gunship_parts_v(Moby *) __asm__("func_L08_002E30E8");
extern void update_gunship_parts_v(Moby *) __asm__("func_L08_002E33F0");
extern s32 gunship_updates_disabled_gp SDATA(gunship_updates_disabled_gp);
extern f32 gunship_path_speed_gp SDATA(gunship_path_speed_gp);
extern f32 gunship_turn_acceleration_degrees_gp SDATA(gunship_turn_acceleration_degrees_gp);
extern f32 gunship_max_turn_speed_degrees_gp SDATA(gunship_max_turn_speed_degrees_gp);
extern s32 g_current_level_index MACRO_ADDR;
extern u8 saved_mission_state[];
extern LevelPath *l08_paths[];
extern Moby *batalia_mobys_r2 __asm__("D_L08_00160058") MACRO_ADDR;

extern s32 truncate_float_to_s32(f32);

extern void MobySpringTurn_r(Moby *, f32, f32 *, f32, f32, f32) __asm__("func_L00_002592B0");

/* Update of the large gunship. First it patrols round the city, and now and then fires a rocket, which turns to a
   random way. When the hero is in the cannon it jumps to the start of its other path and flies along that; when the
   cannon asks for it, it fires a rocket at the cannon.
   KEPT: a turn that is worked out and not used.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l08/gameplay/entities/002deee0.c, FUN_L08_002e24e8. */
void gunship_update_l08(Moby *moby) {
    GunshipVars *vars = (GunshipVars *)moby->pvars;
    PathWalk *route;
    Moby *cannon;
    Moby *rocket;
    Moby *rocket_ahead;
    BataliaCannonVars *cannon_vars;
    Vec4 point;
    Vec4 step;
    Vec4 muzzle;
    Vec4 velocity;
    s32 to;
    s32 next;
    s32 after;
    s32 i;
    s32 slot;
    f32 distance;
    f32 heading;
    f32 next_heading;
    f32 turn;
    f32 pitch;
    f32 yaw;

    if (gunship_updates_disabled_gp != 0) {
        return;
    }
    if (!voice_is_playing(moby, vars->sound)) {
        vars->sound = Moby_PlaySound(3, 4, moby);
    }
    switch (moby->state) {
        case SHIP_STARTS:
            if (saved_mission_state[moby->mission + g_current_level_index * 16] == MISSION_DONE) {
                DeleteMoby(moby);
                return;
            }
            vars->attack.walk.path = l08_paths[vars->attack.walk.path_number];
            vars->patrol.walk.path = l08_paths[vars->patrol.walk.path_number];
            vars->fire_timer = truncate_float_to_s32(scale_by_frame_scale_sq(random_float_between(300.0f, 600.0f)));
            qcopy(&moby->pos, &vars->patrol.walk.path->points[0]);
            spawn_gunship_parts_v(moby);
            moby->state = SHIP_PATROLS;
            moby->rot.z = fast_atan2(vars->patrol.walk.path->points[1].x - moby->pos.x,
                                     vars->patrol.walk.path->points[1].y - moby->pos.y);
            moby->flags |= MOBY_TAKES_HITS;
            break;
        case SHIP_ATTACKS:
            to = (vars->attack.walk.point + vars->attack.walk.path->count + vars->attack.walk.state) %
                 vars->attack.walk.path->count;
            cannon = &batalia_mobys_r2[vars->cannon];
            MobySpringTurn_r(moby,
                             fast_atan2(vars->attack.walk.path->points[to].x - moby->pos.x,
                                        vars->attack.walk.path->points[to].y - moby->pos.y),
                             &vars->turn_velocity, 0.004f, 0.3f, 0.02f);
            process_gunship_part_hits(moby);
            update_gunship_parts_v(moby);
            qcopy(&point, &vars->attack.walk.path->points[to]);
            if (fast_vec_dist(&moby->pos, &point) < 0.5f) {
                vars->attack.walk.point = to;
            }
            FastVecSub(&step, &point, &moby->pos);
            if (FastVecLength(&step) > gunship_path_speed_gp * g_frame_time) {
                vec_scale_to_length(&step, &step, gunship_path_speed_gp * g_frame_time);
            }
            FastVecAdd(&moby->pos, &moby->pos, &step);
            if (moby->command == 0) {
                break;
            }
            moby->command = 0;
            if (random_integer_below(255) & 1) {
                moby_point_position(vars->parts[3].moby, 1, &muzzle);
            } else {
                moby_point_position(vars->parts[4].moby, 1, &muzzle);
            }
            pitch = random_float_between(DEG(10), DEG(30));
            yaw = FastAddRots(fast_atan2(cannon->pos.x - moby->pos.x, cannon->pos.y - moby->pos.y), DEG(180));
            yaw = FastAddRots(yaw, random_float_between(-DEG(15), DEG(45)));
            if (yaw > 0.0f && yaw < 0.34f) {
                yaw = 0.34f;
            } else if (yaw <= 0.0f && yaw > -0.34f) {
                yaw = -0.34f;
            }
            vec_scale_to_length(&velocity, &step, (gunship_path_speed_gp + gunship_path_speed_gp) * g_frame_time);
            rocket = spawn_rocket_435_projectile(&muzzle, cannon, &velocity, pitch, yaw);
            rocket->scale = rocket->pclass->scale / 5.0f;
            cannon_vars = (BataliaCannonVars *)cannon->pvars;
            for (slot = 0; slot < CANNON_ROCKETS; slot++) {
                if (cannon_vars->rockets[slot] == 0) {
                    cannon_vars->rockets[slot] = rocket;
                    break;
                }
            }
            break;
        case SHIP_PATROLS:
            route = &vars->patrol.walk;
            next = (route->point + 1) % route->path->count;
            after = (route->point + 2) % route->path->count;
            heading = fast_atan2(route->path->points[next].x - route->path->points[route->point].x,
                                 route->path->points[next].y - route->path->points[route->point].y);
            next_heading = fast_atan2(route->path->points[after].x - route->path->points[next].x,
                                      route->path->points[after].y - route->path->points[next].y);
            turn = FastSubRots(heading, next_heading);
            distance = fast_vec_dist(&moby->pos, &route->path->points[next]);
            distance /= fast_vec_dist(&route->path->points[route->point], &route->path->points[next]);
            /* not used: it steers to the next point */
            FastAddRots(turn * distance, next_heading);
            heading = fast_atan2(route->path->points[next].x - moby->pos.x, route->path->points[next].y - moby->pos.y);
            SteerAngleWithVelocity(&moby->rot.z, &vars->turn_velocity, heading,
                                   gunship_turn_acceleration_degrees_gp * DEG_TO_RAD * g_frame_time_sq,
                                   gunship_turn_acceleration_degrees_gp * DEG_TO_RAD * g_frame_time_sq,
                                   gunship_max_turn_speed_degrees_gp * DEG_TO_RAD * g_frame_time);
            qcopy(&point, &route->path->points[next]);
            if (fast_vec_dist(&moby->pos, &point) < 0.5f) {
                route->point = next;
            }
            FastVecSub(&step, &point, &moby->pos);
            if (FastVecLength(&step) > gunship_path_speed_gp * g_frame_time) {
                vec_scale_to_length(&step, &step, gunship_path_speed_gp * g_frame_time);
            }
            FastVecAdd(&moby->pos, &moby->pos, &step);
            update_gunship_parts_v(moby);
            if (!fast_dec_timer(&vars->fire_timer)) {
                break;
            }
            vars->fire_timer = truncate_float_to_s32(scale_by_frame_scale_sq(random_float_between(300.0f, 600.0f)));
            moby_point_position(vars->parts[4].moby, 1, &muzzle);
            pitch = random_float_between(-DEG(30), -DEG(15));
            yaw = random_angle_radians();
            vec_scale_to_length(&velocity, &step, (gunship_path_speed_gp + gunship_path_speed_gp) * g_frame_time);
            rocket_ahead = spawn_rocket_435_projectile(&muzzle, 0, &velocity, pitch, yaw);
            if (rocket_ahead != 0) {
                rocket_ahead->rot.z = vars->parts[4].moby->rot.z;
                rocket_ahead->state = ROCKET_FLIES_ON;
                rocket_ahead->rot.y = 0.0f;
            }
            break;
        case SHIP_GOES_TO_ATTACK: {
            LevelPath *path;

            moby->state = SHIP_ATTACKS;
            path = vars->attack.walk.path;
            qcopy(&moby->pos, &path->points[0]);
            moby->rot.z = fast_atan2(path->points[1].x - moby->pos.x, path->points[1].y - moby->pos.y);
            moby->rot.x = 0.0f;
            update_gunship_parts_v(moby);
            break;
        }
        case SHIP_EXPLODES:
            for (i = 1; i < 34; i++) {
                Moby *part = vars->parts[i].moby;
                if (part != 0) {
                    Vec4 *drift = (Vec4 *)part->pvars;
                    spawn_small_explosion(moby, &part->pos, -1, 3.0f, 13.0f);
                    FastVecSub(drift, &part->pos, &moby->pos);
                    vec_scale_to_length(drift, drift, g_frame_time * 5.0f);
                    part->state = SHIP_PART_FALLS;
                    vars->parts[i].moby = 0;
                }
            }
            spawn_small_explosion(moby, &moby->pos, -1, 5.0f, 13.0f);
            DeleteMoby(moby);
            break;
    }
}
extern char *batalia_mobys MACRO_ADDR;

/* ---- Bolt thief ---- */

/* Variables of the bolt thief (MOBY_CLASS_BOLT_THIEF_452). The level gives the paths and the bolts. */
typedef struct BoltThiefVars {
    MobyBlocks blocks; /* 0x000 */
    MobyTargetInfo info; /* 0x020 */
    ColorFade color_fade; /* 0x060 */
    Knockback knockback; /* 0x070 */
    ShipRoute route; /* 0x0D0 past the bolts */
    ShipRoute escape; /* 0x100 where it goes after that, path -1: it is deleted */
    s32 bolt_numbers[10]; /* 0x130 of the bolts near its path, -1 none */
    Moby *bolts[50]; /* 0x158 those that are there; ten at the most */
    s32 start_path; /* 0x220 it starts when the hero is near the first point of this one */
    f32 turn_velocity; /* 0x224 */
    u8 pad_228[4];
    s32 taken; /* 0x22C bolts, only written */
    u8 pad_230[48];
    Manip head; /* 0x260 for the cheat with big heads (assumed) */
} BoltThiefVars;

/* Moby.state */
enum BoltThiefState {
    THIEF_STARTS = 0,
    THIEF_WAITS = 1, /* for the hero */
    THIEF_RUNS_TO_STOP = 2, /* this one to THIEF_PULLS: an older way (assumed). Nothing sets the first of them. */
    THIEF_CALLS = 3,
    THIEF_PULLS = 4,
    THIEF_COLLECTS = 5, /* runs along its path and takes the bolts that it passes */
    THIEF_FLEES = 6,
    THIEF_RESTS = 7, /* until the hero or a rocket comes near */
    THIEF_DIES = 8
};

/* Its animations */
#define THIEF_ANIM_WAITS 1
#define THIEF_ANIM_CALLS 2
#define THIEF_ANIM_RUNS 3
#define THIEF_ANIM_TAKES 6

/* The class of the older bolts (old_bolt_update). The level has none: its bolts are of BOLT_CLASS_*. */
#define OLD_BOLT_CLASS MOBY_CLASS_ONE_BOLT_PICKUP

/* Puts the bolts that the level names for the thief into its list.
   BUG: it looks for the older class of bolts, which is not in the level, so the thieves never take one. */
void build_bolt_thief_target_list(Moby *moby) {
    BoltThiefVars *vars = (BoltThiefVars *)moby->pvars;
    int bolt_class = OLD_BOLT_CLASS;
    char *base = batalia_mobys;
    int *number = &vars->bolt_numbers[0];
    Moby **bolt = &vars->bolts[0];
    int i = 9;
    for (;;) {
        Moby *other = (Moby *)((*number << 8) + (unsigned int)base);
        if (other->oclass == bolt_class) {
            *bolt++ = other;
        }
        --i;
        if (i < 0)
            return;
        ++number;
    }
}
extern float bolt_thief_waypoint_speed_gp SDATA(bolt_thief_waypoint_speed_gp);
extern LevelPath *batalia_path_table_r[] __asm__("D_L08_001B0FB0");

/* Moby.state of an older bolt, which the bolt thief takes too */
enum OldBoltState {
    OLD_BOLT_STARTS = 0,
    OLD_BOLT_LIES = 1,
    OLD_BOLT_IS_TAKEN = 2, /* turns to the hero */
    OLD_BOLT_FLIES = 3, /* to the hero; to the thief when that calls it */
    OLD_BOLT_FALLS = 4, /* the thief sets it for one that it has pulled to itself */
    OLD_BOLT_LANDS = 5 /* with two hops, Moby.command counts them */
};

/* Update of the bolt thief. When the hero comes near it runs along its path to take the bolts there before them. At
   the end it vanishes, or runs on along its other path: that one goes round, and there it stays ahead of the hero,
   resting when they are far. One hit throws it into the air, and where it lands it explodes. */
void Batalia_BoltThiefUpdate(Moby *moby) {
    Vec4A to;
    Vec4A step;
    BoltThiefVars *vars;

    vars = (BoltThiefVars *)moby->pvars;
    apply_big_head_cheat(2.5f, (int)moby, 1, &vars->head);
    if (moby->visible != 0) {
        if (fast_vec_dist(&moby->pos, batalia_camera_pos) < 29.0f) {
            set_ground_height_band(moby);
            moby->shadow_range = 23;
        }
    }
    if (MobyGetHitMessage(moby, HIT_FROM_MOBY | HIT_ELECTRIC, 0) != 0 && moby->state != THIEF_DIES) {
        int i;

        /* It lets go of the bolts that it called. */
        for (i = 0; i < 50; i++) {
            Moby *bolt = vars->bolts[i];

            if (bolt != 0 && bolt->state == OLD_BOLT_FLIES) {
                bolt->state = OLD_BOLT_LIES;
            }
        }
        vars->knockback.gravity = 0.008f;
        vars->knockback.drag = 0.0005f;
        vars->knockback.speed = g_frame_time_r * 8.0f;
        vars->knockback.flags = 1;
        vars->knockback.rise_speed = g_frame_time_r * 10.0f;
        vars->knockback.unk_3D = 0;
        InitKnockback(moby, &vars->knockback,
                      fast_atan2(moby->pos.x - g_hero.motion.pos.f[0], moby->pos.y - g_hero.motion.pos.f[1]), 4, 1, 0);
        vars->color_fade.color[0] = 120;
        SetDeathBits(moby, 0, -1);
        moby->state = THIEF_DIES;
    }
    moby->hit_slot = MOBY_NO_HIT;
    switch (moby->state) {
        case THIEF_STARTS:
            vars->route.walk.path = batalia_path_table_r[vars->route.walk.path_number];
            qcopy(&moby->pos, &vars->route.walk.path->points[0]);
            vars->route.walk.point = 1;
            if (vars->escape.walk.path_number >= 0) {
                vars->escape.walk.path = batalia_path_table_r[vars->escape.walk.path_number];
                vars->escape.walk.point = 1;
            }
            moby->flags |= MOBY_IS_TARGET;
            vars->info.wrench_sound = 0;
            moby->spawn_frame = g_hero.moby->spawn_frame;
            clear_u64_value(&vars->info.velocity);
            moby->state = THIEF_WAITS;
            if (moby->next_seq != THIEF_ANIM_WAITS) {
                MobyBlendAnimation(moby, THIEF_ANIM_WAITS, 0, 0);
            }
            break;
        case THIEF_WAITS:
            qcopy(&to, &batalia_path_table_r[vars->start_path]->points[0]);
            if (fast_vec_dist(&g_hero.motion.pos, &to) < 24.0f) {
                build_bolt_thief_target_list((char *)moby);
                moby->state = THIEF_COLLECTS;
                if (moby->next_seq != THIEF_ANIM_RUNS) {
                    MobyBlendAnimation(moby, THIEF_ANIM_RUNS, 0, 6);
                }
            }
            break;
        case THIEF_RUNS_TO_STOP: {
            PathWalk *walk;
            LevelPath *path;
            int next;
            float yaw;

            walk = &vars->route.walk;
            next = (walk->point + walk->path->count + walk->state) % walk->path->count;
            yaw = fast_atan2(walk->path->points[next].x - moby->pos.x, walk->path->points[next].y - moby->pos.y);
            MobySpringTurn((char *)moby, &vars->turn_velocity, yaw, 0.01f, 0.3f, 0.1f);
            path = walk->path;
            qcopy(&to, &path->points[next]);
            if (path->points[next].w == 0.0f) {
                moby->state = THIEF_CALLS;
                if (moby->next_seq != THIEF_ANIM_CALLS) {
                    MobyBlendAnimation(moby, THIEF_ANIM_CALLS, 0, 6);
                }
            } else {
                FastVecSub(&step, &to, &moby->pos);
                vec_scale_to_length(&step, &step, bolt_thief_waypoint_speed_gp * g_frame_time_r);
                FastVecAdd(&moby->pos, &moby->pos, &step);
                if (fast_vec_dist(&moby->pos, &to) < 0.5f) {
                    walk->point = next;
                }
            }
            break;
        }
        case THIEF_CALLS:
            moby->anim_speed = 3.0f;
            if (moby->anim_flags & MOBY_ANIM_LOOPED) {
                int i;

                build_bolt_thief_target_list((char *)moby);
                for (i = 0; i < 50; i++) {
                    Moby *bolt = vars->bolts[i];

                    if (bolt != 0 && (signed char)bolt->state >= 0) {
                        bolt->state = OLD_BOLT_FLIES;
                    }
                }
                moby->state = THIEF_PULLS;
                if (moby->next_seq != THIEF_ANIM_TAKES) {
                    MobyBlendAnimation(moby, THIEF_ANIM_TAKES, 0, 6);
                }
                moby->anim_speed = 1.0f;
            }
            break;
        case THIEF_PULLS: {
            int left;
            int i;

            left = 0;
            for (i = 0; i < 50; i++) {
                Moby *bolt = vars->bolts[i];

                if (bolt != 0 && (signed char)bolt->state >= 0) {
                    moby_point_position(moby, 0, &step);
                    left++;
                    FastVecSub(&to, &step, &bolt->pos);
                    ClampVectorLength(&to, g_frame_time_r * 4.0f);
                    FastVecAdd(&bolt->pos, &bolt->pos, &to);
                    if (FastVecLength(&to) < 2.0f * g_frame_time_r) {
                        bolt->state = OLD_BOLT_FALLS;
                        vars->bolts[i] = 0;
                        vars->taken++;
                    }
                }
            }
            if (left == 0) {
                moby->state = THIEF_COLLECTS;
                if (moby->next_seq != THIEF_ANIM_RUNS) {
                    MobyBlendAnimation(moby, THIEF_ANIM_RUNS, 0, 6);
                }
            }
            break;
        }
        case THIEF_COLLECTS: {
            PathWalk *walk;
            int next;
            int found;
            int i;
            float yaw;

            walk = &vars->route.walk;
            found = 0;
            next = (walk->point + walk->path->count + walk->state) % walk->path->count;
            yaw = fast_atan2(walk->path->points[next].x - moby->pos.x, walk->path->points[next].y - moby->pos.y);
            MobySpringTurn((char *)moby, &vars->turn_velocity, yaw, 0.01f, 0.3f, 0.1f);
            qcopy(&to, &walk->path->points[next]);
            for (i = 0; i < 50; i++) {
                Moby *bolt = vars->bolts[i];

                if (bolt != 0 && (signed char)bolt->state >= 0) {
                    if (vec_distance_xy(&moby->pos, &bolt->pos) < 6.0f) {
                        if (moby->next_seq != THIEF_ANIM_TAKES) {
                            MobyBlendAnimation(moby, THIEF_ANIM_TAKES, 0, scale_ticks(20));
                        }
                        begin_bolt_attraction(vars->bolts[i], (int)moby, 0.0f, 0.0f);
                        vars->bolts[i] = 0;
                    }
                    found = 1;
                }
            }
            if (found == 0 && moby->next_seq != THIEF_ANIM_RUNS) {
                MobyBlendAnimation(moby, THIEF_ANIM_RUNS, 0, scale_ticks(20));
            }
            if (walk->path->count - 1 == next) {
                if (vars->escape.walk.path_number >= 0) {
                    moby->state = THIEF_FLEES;
                    break;
                }
                DeleteMoby(moby);
                return;
            }
            FastVecSub(&step, &to, &moby->pos);
            vec_scale_to_length(&step, &step, bolt_thief_waypoint_speed_gp * g_frame_time_r);
            FastVecAdd(&moby->pos, &moby->pos, &step);
            if (fast_vec_dist(&moby->pos, &to) < 0.5f) {
                walk->point = next;
            }
            break;
        }
        case THIEF_FLEES: {
            PathWalk *walk;
            int next;
            float yaw;

            walk = &vars->escape.walk;
            next = (walk->point + walk->path->count + walk->state) % walk->path->count;
            yaw = fast_atan2(walk->path->points[next].x - moby->pos.x, walk->path->points[next].y - moby->pos.y);
            MobySpringTurn((char *)moby, &vars->turn_velocity, yaw, 0.01f, 0.3f, 0.1f);
            qcopy(&to, &walk->path->points[next]);
            FastVecSub(&step, &to, &moby->pos);
            vec_scale_to_length(&step, &step, bolt_thief_waypoint_speed_gp * g_frame_time_r);
            FastVecAdd(&moby->pos, &moby->pos, &step);
            if (fast_vec_dist(&moby->pos, &to) < 0.5f) {
                walk->point = next;
            }
            if (fast_vec_dist(&g_hero.motion.pos, &moby->pos) > 19.0f) {
                moby->state = THIEF_RESTS;
            }
            break;
        }
        case THIEF_RESTS: {
            Hero *hero;
            float distance;
            float yaw;

            hero = &g_hero;
            yaw = fast_atan2(hero->motion.pos.f[0] - moby->pos.x, hero->motion.pos.f[1] - moby->pos.y);
            MobySpringTurn((char *)moby, &vars->turn_velocity, yaw, 0.01f, 0.3f, 0.1f);
            distance = fast_vec_dist(&hero->motion.pos, &moby->pos);
            if (distance < 17.0f || find_homing_missile_by_target(moby) != 0) {
                PathWalk *walk;
                int next;

                walk = &vars->escape.walk;
                next = (walk->point + walk->path->count + walk->state) % walk->path->count;
                moby->state = THIEF_FLEES;
                if (fast_vec_dist(&hero->motion.pos, &walk->path->points[next]) < distance) {
                    walk->state *= -1;
                }
            }
            break;
        }
        case THIEF_DIES:
            if (step_moby_motion(moby, &vars->knockback) & (KNOCK_HIT_GROUND | KNOCK_TOUCHES)) {
                spawn_small_explosion(moby, &moby->pos, -1, 1.0f, 13.0f);
                DeleteMoby(moby);
                return;
            }
            if (moby->pos.z < 5.0f) {
                DeleteMoby(moby);
                return;
            }
            break;
    }
    StepColorFade(moby, &vars->color_fade);
}

/* ---- Older bolts ---- */

/* Nothing of this level uses what follows up to draw_old_bolt_glint: it is an older version of the
   bolts (bolt_update in src/overlays/shared/bolts_and_wrench.c), for classes that are in no level. */

/* Variables of an older bolt */
typedef struct OldBoltVars {
    float rest_pos[4]; /* 0x00 where it lies. While it flies, its turn per frame is a matrix that starts here. */
    float rest_rot[4]; /* 0x10 the slope of the ground there */
    float carried_pos[4]; /* 0x20 the two as the carrier sees them; when it lands, where it comes to rest */
    float carried_rot[4]; /* 0x30 */
    float velocity[4]; /* 0x40 per frame */
    float spin_x, spin_y, spin_z; /* 0x50 per frame, when it lands */
    int pad5C;
    float yaw; /* 0x60 round the place where it lies; the height at which it starts to fall */
    float roll; /* 0x64 round itself; when it flies, how much it bends to a side */
    int timer; /* 0x68 */
    short glint_is_on; /* 0x6C */
    short no_ground; /* 0x6E not 0: it does not look for the ground below at the start */
    union {
        int glint_timer;
        float own_speed; /* when it flies */
    } u70;
    float glint_angle; /* 0x74; when it flies, how fast it is pulled to the hero */
    union {
        int glint_colour;
        Moby *target; /* it flies to this moby */
    } u78;
    union {
        Moby *carrier; /* the moby it lies on, 0 none */
        float aim_height; /* above the target */
    } u7C;
} OldBoltVars;

#define GLINT_FRAMES 24
#define GLINT_FADE_STEP 0x5000000 /* the alpha of the colour */
#define GLINT_TEXTURE 19
#define BOLT_SOURCE_HAS_NO_NUMBER 0x80

/* CheckpointState of the level, read as bytes */
typedef struct KilledMobys {
    unsigned char pad[1108];
    unsigned char killed[1]; /* MobyStates.killed */
} KilledMobys;

extern void set_old_bolt_rest_rot(Moby *moby, float *normal);
extern void get_old_bolt_pose(Moby *moby, float *pos, float *rot);
extern void draw_old_bolt_glint(Moby *moby);

extern float step_angle_toward_target_v(float *, float, float, int) __asm__("func_L00_0025CC58");

extern void init_bolt_hud_r(void) __asm__("func_L00_0023A658");

extern int l08_bolt_pickup_last_collection_sound_frame SDATA(l08_bolt_pickup_last_collection_sound_frame);
/* Floats: KEPT as `short`, which gives the right way to read them. */
extern short batalia_bolt_scale, batalia_bolt5_scale, batalia_bolt10_scale;
#define AS_FLOAT(number) (*(float *)&number)
extern float l08_bolt_pickup_collection_target_speed SDATA(l08_bolt_pickup_collection_target_speed);
extern float l08_bolt_pickup_collection_acceleration SDATA(l08_bolt_pickup_collection_acceleration);
extern float l08_bolt_pickup_collection_launch_spin_speed_degrees
    SDATA(l08_bolt_pickup_collection_launch_spin_speed_degrees);
extern float l08_bolt_pickup_detached_fall_spin_speed_degrees SDATA(l08_bolt_pickup_detached_fall_spin_speed_degrees);
extern float bolt_pickup_default_surface_orbit_speed_degrees SDATA(bolt_pickup_default_surface_orbit_speed_degrees);
extern float l08_bolt_pickup_default_surface_roll_speed_degrees
    SDATA(l08_bolt_pickup_default_surface_roll_speed_degrees);
extern float l08_five_bolt_pickup_surface_orbit_speed_degrees SDATA(l08_five_bolt_pickup_surface_orbit_speed_degrees);
extern float five_bolt_pickup_surface_roll_speed_degrees SDATA(five_bolt_pickup_surface_roll_speed_degrees);
extern float l08_ten_bolt_pickup_surface_orbit_speed_degrees SDATA(l08_ten_bolt_pickup_surface_orbit_speed_degrees);
extern float ten_bolt_pickup_surface_roll_speed_degrees SDATA(ten_bolt_pickup_surface_roll_speed_degrees);
extern int bolt_pickup_collection_alpha_fade_enabled SDATA(bolt_pickup_collection_alpha_fade_enabled);
extern int l08_bolt_pickup_collection_scale_fade_enabled SDATA(l08_bolt_pickup_collection_scale_fade_enabled);
extern int bolt_pickup_rotating_quad_enabled SDATA(bolt_pickup_rotating_quad_enabled);
extern int l08_bolt_pickup_initial_rotating_quad_color SDATA(l08_bolt_pickup_initial_rotating_quad_color);
extern float l08_bolt_pickup_surface_return_base_duration SDATA(l08_bolt_pickup_surface_return_base_duration);
extern CollisionHit batalia_coll_hit;
extern s32 gBolts MACRO_ADDR;
extern Moby *batalia_mobys_last MACRO_ADDR;
extern KilledMobys l08_bolt_pickup_collection_marks_by_save_id;
extern KilledMobys l08_bolt_pickup_mission_gated_collection_marks_by_save_id;
extern unsigned char batalia_mission_group_state[] MACRO_ADDR;
extern unsigned char saved_mission_state_r[][16] __asm__("D_0014C150");
extern BoltSource bolt_source_stats[][BOLT_SOURCES];

extern int batalia_coll_hit_moby;
extern unsigned char gold_bolts_collected[][4];

/* Update of an older bolt. It lies on the ground, or on something that moves, and turns, with a sparkle now and
   then. When the hero comes near it turns to them, flies to them in a curve and is counted. When what it lies on
   goes away it falls, and lands with two hops.
   KEPT: the variables read again under a second name in some states; the bolt that lands reads the hit under one
   too. */
void old_bolt_update(Moby *moby) {
    float way[4];
    float aim[4];
    float offset[4];
    float matrix[16];

    switch (moby->state) {
        case OLD_BOLT_STARTS: {
            OldBoltVars *vars = (OldBoltVars *)moby->pvars;
            Moby *ground;

            switch (moby->oclass) {
                case MOBY_CLASS_ONE_BOLT_PICKUP:
                    moby->scale = moby->pclass->scale * AS_FLOAT(batalia_bolt_scale);
                    break;
                case MOBY_CLASS_FIVE_BOLT_PICKUP:
                    moby->scale = moby->pclass->scale * AS_FLOAT(batalia_bolt5_scale);
                    break;
                case MOBY_CLASS_TEN_BOLT_PICKUP:
                    moby->scale = moby->pclass->scale * AS_FLOAT(batalia_bolt10_scale);
                    break;
            }
            ground = 0;
            if (l08_bolt_pickup_last_collection_sound_frame > batalia_frame_count) {
                l08_bolt_pickup_last_collection_sound_frame = batalia_frame_count;
            }
            moby->flags &= ~MOBY_OWN_MATRIX;
            qcopy(vars->rest_pos, &moby->pos);
            if (vars->no_ground == 0) {
                vec_scale_to_length(aim, &moby->rot_row2, 0.1f);
                FastVecAdd(aim, aim, &moby->pos);
                FastVecScale(offset, &moby->rot_row2, -2.0f);
                FastVecAdd(offset, offset, &moby->pos);
                if (coll_line(aim, offset, COLL_NO_SHAPES, 0, 0) != 0) {
                    qcopy(vars->rest_pos, &batalia_coll_hit.point);
                    ground = (Moby *)batalia_coll_hit.moby;
                    vec_scale_to_length(way, &batalia_coll_hit.normal, 1.0f);
                } else {
                    qcopy(vars->rest_pos, &moby->pos);
                    clear_u64_value(way);
                    way[2] = 1.0f;
                }
            }
            set_old_bolt_rest_rot(moby, way);
            vars->yaw = random_angle_radians();
            vars->roll = moby->rot.x;
            get_old_bolt_pose(moby, (float *)&moby->pos, (float *)&moby->rot);
            if (ground != 0 && get_moby_ride(ground) != 0) {
                vars->u7C.carrier = ground;
                pose_to_moby_space(moby, ground, vars->rest_pos, vars->rest_rot, vars->carried_pos, vars->carried_rot);
            }
            moby->state = OLD_BOLT_LIES;
            vars->glint_is_on = 0;
            vars->u70.glint_timer = truncate_float_to_s32(random_float_between(0.0f, (float)scale_ticks(600)));
            vars->u78.glint_colour = l08_bolt_pickup_initial_rotating_quad_color;
            break;
        }
        case OLD_BOLT_LIES: {
            OldBoltVars *vars = (OldBoltVars *)moby->pvars;

            if (vars->u7C.carrier != 0) {
                pose_from_moby_space(moby, vars->u7C.carrier, vars->carried_pos, vars->carried_rot, vars->rest_pos,
                                     vars->rest_rot);
                if ((signed char)vars->u7C.carrier->state < 0) {
                    vars = (OldBoltVars *)moby->pvars;
                    clear_u64_value(vars->velocity);
                    build_axis_roll_matrix(vars, &moby->rot_row1,
                                           l08_bolt_pickup_detached_fall_spin_speed_degrees * DEG_TO_RAD *
                                               g_frame_time);
                    moby->state = OLD_BOLT_FALLS;
                    break;
                }
            }
            if (absolute_float(moby->pos.z - g_hero.motion.pos.f[2]) < g_hero.reach_distance &&
                vec_distance_xy(&moby->pos, g_hero.motion.pos.f) < g_hero.reach_height) {
                vars->timer = scale_ticks(1);
                moby->state = OLD_BOLT_IS_TAKEN;
            }
            if (moby->visible == 0) {
                if (moby > batalia_mobys_last && vec_distance_xy(&moby->pos, &g_hero.motion.pos) > 24.0f) {
                    DeleteMoby(moby);
                    return;
                }
                break;
            }
            switch (moby->oclass) {
                case MOBY_CLASS_TEN_BOLT_PICKUP:
                    vars->yaw = FastAddRots(vars->yaw, l08_ten_bolt_pickup_surface_orbit_speed_degrees * DEG_TO_RAD *
                                                           g_frame_time);
                    vars->roll =
                        FastAddRots(vars->roll, ten_bolt_pickup_surface_roll_speed_degrees * DEG_TO_RAD * g_frame_time);
                    break;
                case MOBY_CLASS_FIVE_BOLT_PICKUP:
                    vars->yaw = FastAddRots(vars->yaw, l08_five_bolt_pickup_surface_orbit_speed_degrees * DEG_TO_RAD *
                                                           g_frame_time);
                    vars->roll = FastAddRots(vars->roll,
                                             five_bolt_pickup_surface_roll_speed_degrees * DEG_TO_RAD * g_frame_time);
                    break;
                default:
                    vars->yaw = FastAddRots(vars->yaw, bolt_pickup_default_surface_orbit_speed_degrees * DEG_TO_RAD *
                                                           g_frame_time);
                    vars->roll = FastAddRots(vars->roll, l08_bolt_pickup_default_surface_roll_speed_degrees *
                                                             DEG_TO_RAD * g_frame_time);
                    break;
            }
            get_old_bolt_pose(moby, (float *)&moby->pos, (float *)&moby->rot);
            if (vars->glint_is_on != 0) {
                vars->glint_angle = FastAddRots(vars->glint_angle, g_frame_time * DEG(300));
                if (vars->u70.glint_timer > GLINT_FRAMES / 2) {
                    vars->u78.glint_colour += GLINT_FADE_STEP;
                } else {
                    vars->u78.glint_colour -= GLINT_FADE_STEP;
                }
                if (fast_dec_timer(&vars->u70.glint_timer) != 0) {
                    vars->glint_is_on = 0;
                    vars->u70.glint_timer =
                        truncate_float_to_s32(random_float_between((float)scale_ticks(300), (float)scale_ticks(600)));
                } else if (moby->visible != 0 && bolt_pickup_rotating_quad_enabled != 0) {
                    AddDrawCallback(draw_old_bolt_glint, moby);
                    return;
                }
            } else if (fast_dec_timer(&vars->u70.glint_timer) != 0) {
                vars->u70.glint_timer = GLINT_FRAMES;
                vars->glint_angle = random_angle_radians();
                vars->glint_is_on = 1;
            }
            break;
        }
        case OLD_BOLT_IS_TAKEN: {
            OldBoltVars *vars = (OldBoltVars *)moby->pvars;

            euler_to_matrix(matrix, vars->rest_rot);
            qcopy(way, matrix + 8);
            if (fast_dec_timer(&vars->timer) != 0) {
                OldBoltVars *vars2 = (OldBoltVars *)moby->pvars;
                float k = DEG(1);

                FastVecSub(aim, &moby->pos, &g_hero.motion.pos);
                vec_scale_to_length(aim, aim, 1.0f);
                FastVecCross(aim, way, aim);
                build_axis_roll_matrix(vars2, aim,
                                       l08_bolt_pickup_collection_launch_spin_speed_degrees * k * g_frame_time);
                moby->flags |= MOBY_OWN_MATRIX;
                vec_scale_to_length(vars2->velocity, way, g_frame_time * 8.0f);
                vars2->glint_angle = 0.0f;
                vars2->u70.own_speed = g_frame_time * 8.0f;
                vars2->u78.target = g_hero.moby;
                vars2->u7C.aim_height = 0.5f;
                if (l08_bolt_pickup_last_collection_sound_frame + scale_ticks(3) < batalia_frame_count) {
                    l08_bolt_pickup_last_collection_sound_frame = batalia_frame_count;
                    Moby_PlaySound(0, 32, moby);
                    vars2->roll = 0.0f;
                } else {
                    vars2->roll = random_float_between(-30.0f, 30.0f) * k;
                }
                moby->state = OLD_BOLT_FLIES;
            } else {
                if (scale_ticks(10) < vars->timer) {
                    float t = FastAddRots(vars->yaw, FastSin((float)(vars->timer % 8 - 4) * 0.7854f) * DEG(10));

                    step_angle_toward_target_v(&vars->yaw, t, DEG(30), 0);
                } else {
                    float t = FastAddRots(
                        fast_atan2(g_hero.motion.pos.f[0] - moby->pos.x, g_hero.motion.pos.f[1] - moby->pos.y),
                        DEG(90));

                    step_angle_toward_target_v(&vars->yaw, t, DEG(5), 0);
                    if (FastDiffRots(vars->yaw, t) < DEG(5)) {
                        vars->timer = 0;
                    }
                }
                get_old_bolt_pose(moby, (float *)&moby->pos, (float *)&moby->rot);
            }
            break;
        }
        case OLD_BOLT_FLIES: {
            OldBoltVars *vars = (OldBoltVars *)moby->pvars;
            float distance;
            float fade_distance;

            if (vars->u78.target == 0) {
                break;
            }
            vec_scale_to_length(aim, &vars->u78.target->rot_row2, vars->u7C.aim_height);
            FastVecAdd(aim, aim, &vars->u78.target->pos);
            FastVecSub(way, aim, &moby->pos);
            if (vars->roll != 0.0f) {
                float sine = FastSin(vars->roll);
                float cosine = FastCos(vars->roll);

                way[0] = cosine * way[0] + sine * way[1];
                way[1] = cosine * way[1] - sine * way[0];
            }
            distance = fast_vec_dist(aim, &moby->pos);
            vec_scale_to_length(vars->velocity, vars->velocity, vars->u70.own_speed);
            FastVecAdd(&moby->pos, &moby->pos, vars->velocity);
            vec_scale_to_length(way, way, vars->glint_angle);
            FastVecAdd(&moby->pos, &moby->pos, way);
            FastVecAdd(&moby->pos, &moby->pos, &g_hero.motion.platform_carry);
            FastVecSub(offset, &moby->pos, &g_hero.ground_point);
            transform_vector(offset, offset, g_hero.inv_rot_matrix);
            if (vars->u78.target->oclass != MOBY_CLASS_RATCHET || offset[2] > 0.0f) {
                ApproachValue(&vars->u70.own_speed, 0.0f, l08_bolt_pickup_collection_acceleration * g_frame_time_sq);
                ApproachValue(&vars->glint_angle, l08_bolt_pickup_collection_target_speed * g_frame_time,
                              l08_bolt_pickup_collection_acceleration * g_frame_time_sq);
            } else {
                vec_scale_to_length(matrix, &g_hero.rot_matrix[8], vars->u70.own_speed);
                FastVecSub(matrix + 4, matrix, vars->velocity);
                ClampVectorLength(matrix + 4, l08_bolt_pickup_collection_acceleration * g_frame_time_sq);
                FastVecAdd(vars->velocity, vars->velocity, matrix + 4);
            }
            if (distance < vars->glint_angle) {
                vars->glint_angle = distance;
            }
            fade_distance = vars->glint_angle * (float)scale_ticks(20);
            if (distance < fade_distance) {
                if (fast_vec_dist(aim, &moby->pos) > 0.52f) {
                    if (bolt_pickup_collection_alpha_fade_enabled != 0) {
                        moby->alpha =
                            (fast_vec_dist(aim, &moby->pos) + fade_distance) * 128.0f / (fade_distance + fade_distance);
                    }
                    if (l08_bolt_pickup_collection_scale_fade_enabled != 0) {
                        moby->scale = moby->pclass->scale * AS_FLOAT(batalia_bolt_scale) *
                                      (fast_vec_dist(aim, &moby->pos) + fade_distance) /
                                      (fade_distance + fade_distance);
                    }
                } else {
                    int value;
                    int spin;
                    float k;
                    float size;
                    Moby *source;

                    switch (moby->oclass) {
                        case MOBY_CLASS_COLLECTED_COUNT_BOLT_BONUS_PICKUP: {
                            int i;
                            int j;
                            int n;

                            gold_bolts_collected[g_current_level_index][moby->command] = 1;
                            n = 0;
                            for (i = 0; i < 20; i++) {
                                for (j = 0; j < 4; j++) {
                                    if (gold_bolts_collected[i][j] != 0) {
                                        n++;
                                    }
                                }
                            }
                            value = n * 100;
                            break;
                        }
                        case MOBY_CLASS_TEN_BOLT_PICKUP:
                            value = 10;
                            break;
                        case MOBY_CLASS_FIVE_BOLT_PICKUP:
                            value = 5;
                            break;
                        default:
                            value = 1;
                            break;
                    }
                    k = 0.7f;
                    random_vector(matrix, g_frame_time * k, g_frame_time);
                    FastVecScale(matrix + 4, matrix, 10.0f);
                    FastVecAdd(matrix + 4, matrix + 4, &moby->pos);
                    spin = random_integer_below(2);
                    if (spin == 0) {
                        spin--;
                    }
                    size = random_float_between(0.4f, 0.5f);
                    spawn_flare_particle(matrix + 4, scale_ticks(25), size * 0.2f, size, 0x7F207F7F, 0, spin, matrix,
                                         0.0f);
                    spin = -spin;
                    spawn_flare_particle(matrix + 4, scale_ticks(25), size * 0.14f, size * k, 0x7F7F7F7F, 1, spin,
                                         matrix, 0.0f);
                    source = moby->parent;
                    if (source && !(source->bolt_source & BOLT_SOURCE_HAS_NO_NUMBER)) {
                        bolt_source_stats[g_current_level_index][source->bolt_source].bolts += value;
                    }
                    gBolts += value;
                    level_bolts[g_current_level_index] += value;
                    show_hud_element(HUD_SLOT_BOLTS, HUD_ICON_BOLTS, init_bolt_hud_r, update_bolt_hud, draw_bolt_hud,
                                     &gBolts, 9999999);
                    if (moby < batalia_mobys_last) {
                        l08_bolt_pickup_collection_marks_by_save_id.killed[(short)moby->save_id] = moby->mission + 2;
                        if (moby->mission == MISSION_NONE ||
                            (batalia_mission_group_state[moby->mission] != MISSION_DONE &&
                             saved_mission_state_r[g_current_level_index][moby->mission] == MISSION_DONE)) {
                            l08_bolt_pickup_mission_gated_collection_marks_by_save_id.killed[(short)moby->save_id] =
                                moby->mission + 2;
                        }
                    }
                    DeleteMoby(moby);
                    return;
                }
            }
            multiply_matrix3x3(&moby->rot_row0, vars, &moby->rot_row0);
            break;
        }
        case OLD_BOLT_FALLS: {
            OldBoltVars *vars = (OldBoltVars *)moby->pvars;

            FastVecAdd(&moby->pos, &moby->pos, vars->velocity);
            vars->velocity[2] -= g_frame_time_sq * 10.8f;
            multiply_matrix3x3(&moby->rot_row0, vars, &moby->rot_row0);
            if (moby->pos.z < 2.0f || moby->pos.x > 510.0f || moby->pos.x < 2.0f || moby->pos.y > 510.0f ||
                moby->pos.y < 2.0f) {
                int value;
                Moby *source;

                switch (moby->oclass) {
                    case MOBY_CLASS_TEN_BOLT_PICKUP:
                        value = 10;
                        break;
                    case MOBY_CLASS_FIVE_BOLT_PICKUP:
                        value = 5;
                        break;
                    default:
                        value = 1;
                        break;
                }
                source = moby->parent;
                if (source && !(source->bolt_source & BOLT_SOURCE_HAS_NO_NUMBER)) {
                    bolt_source_stats[g_current_level_index][source->bolt_source].bolts += value;
                }
                gBolts += value;
                level_bolts[g_current_level_index] += value;
                DeleteMoby(moby);
                return;
            }
            if (moby->pos.z < vars->yaw - 4.0f && moby->pos.z < g_hero.motion.pos.f[2] - 4.0f) {
                OldBoltVars *vars2 = (OldBoltVars *)moby->pvars;

                *(VecQuad *)vars2->rest_rot = *(VecQuad *)&g_hero.motion.rot.i[0];
                vars2->timer = scale_ticks(1);
                moby->state = OLD_BOLT_IS_TAKEN;
                break;
            }
            if (coll_sphere(0.25f, &moby->pos, COLL_NO_SHAPES | COLL_SKIPS_GROUND, moby) != 0) {
                FastVecSub(way, &moby->pos, &batalia_coll_hit.point);
                reflect_vector(vars->velocity, vars->velocity, way);
                if (fast_atan2(way[2], vector_length_xy(way)) < DEG(45) &&
                    fast_atan2(batalia_coll_hit.normal.f[2], vector_length_xy(&batalia_coll_hit.normal)) < DEG(45)) {
                    CollisionHit *hit = &batalia_coll_hit;
                    int n;
                    float step;

                    moby->flags &= ~MOBY_OWN_MATRIX;
                    vars = (OldBoltVars *)moby->pvars;
                    n = truncate_float_to_s32(scale_by_frame_scale_sq(l08_bolt_pickup_surface_return_base_duration +
                                                                      random_float_between(-10.0f, 10.0f)));
                    step = 1.0f / IntToFloat(n);
                    qcopy(vars->rest_pos, &hit->point);
                    matrix_to_euler(&moby->rot_row0, &moby->rot);
                    vec_scale_to_length(way, &hit->normal, 1.0f);
                    set_old_bolt_rest_rot(moby, way);
                    vars->yaw = random_angle_radians();
                    vars->roll = random_angle_radians();
                    get_old_bolt_pose(moby, vars->carried_pos, vars->carried_rot);
                    FastVecSub(vars->velocity, vars->carried_pos, &moby->pos);
                    FastVecScale(vars->velocity, vars->velocity, step);
                    if (hit->moby != 0) {
                        unsigned char *ride = get_moby_ride(hit->moby);

                        if (ride != 0) {
                            FastVecAdd(vars->velocity, vars->velocity, ride + 16);
                            FastVecScale(aim, ride + 16, IntToFloat(n));
                            FastVecAdd(vars->carried_pos, vars->carried_pos, aim);
                            FastVecAdd(vars->rest_pos, vars->rest_pos, aim);
                        }
                    }
                    vars->velocity[2] += g_frame_time_sq * 10.8f * (float)(n >> 1);
                    vars->spin_x = FastSubRots(vars->carried_rot[0], moby->rot.x) * step;
                    vars->spin_y = FastSubRots(vars->carried_rot[1], moby->rot.y) * step;
                    vars->spin_z = FastSubRots(vars->carried_rot[2], moby->rot.z) * step;
                    moby->state = OLD_BOLT_LANDS;
                    vars->timer = n;
                    vars->u7C.carrier = batalia_coll_hit_moby;
                    if (absolute_float(moby->pos.z - g_hero.motion.pos.f[2]) < g_hero.reach_distance &&
                        vec_distance_xy(&moby->pos, g_hero.motion.pos.f) < g_hero.reach_height) {
                        OldBoltVars *vars2 = (OldBoltVars *)moby->pvars;

                        vars2->timer = scale_ticks(1);
                        moby->state = OLD_BOLT_IS_TAKEN;
                    }
                }
            }
            break;
        }
        case OLD_BOLT_LANDS: {
            OldBoltVars *vars = (OldBoltVars *)moby->pvars;

            moby->rot.x = FastAddRots(moby->rot.x, vars->spin_x);
            moby->rot.y = FastAddRots(moby->rot.y, vars->spin_y);
            moby->rot.z = FastAddRots(moby->rot.z, vars->spin_z);
            FastVecAdd(&moby->pos, &moby->pos, vars->velocity);
            vars->velocity[2] -= g_frame_time_sq * 10.8f;
            if (fast_dec_timer(&vars->timer) != 0) {
                int n;
                float step;

                if (absolute_float(moby->pos.z - g_hero.motion.pos.f[2]) < g_hero.reach_distance &&
                    vec_distance_xy(&moby->pos, g_hero.motion.pos.f) < g_hero.reach_height) {
                    vars->timer = scale_ticks(1);
                    moby->state = OLD_BOLT_IS_TAKEN;
                    break;
                }
                if (moby->command != 0) {
                    moby->state = OLD_BOLT_LIES;
                    if (vars->u7C.carrier != 0) {
                        OldBoltVars *vars2 = (OldBoltVars *)moby->pvars;

                        pose_to_moby_space(moby, vars2->u7C.carrier, vars2->rest_pos, vars2->rest_rot,
                                           vars2->carried_pos, vars2->carried_rot);
                    } else {
                        qcopy(&moby->pos, vars->carried_pos);
                        qcopy(&moby->rot, vars->carried_rot);
                    }
                    break;
                }
                n = truncate_float_to_s32((float)scale_ticks(20));
                step = 1.0f / IntToFloat(n);
                moby->command++;
                vars->spin_x = FastSubRots(vars->carried_rot[0], moby->rot.x) * step;
                vars->spin_y = FastSubRots(vars->carried_rot[1], moby->rot.y) * step;
                vars->spin_z = FastSubRots(vars->carried_rot[2], moby->rot.z) * step;
                FastVecSub(vars->velocity, vars->carried_pos, &moby->pos);
                FastVecScale(vars->velocity, vars->velocity, step);
                vars->timer = n;
                if (vars->u7C.carrier != 0) {
                    unsigned char *ride = get_moby_ride(vars->u7C.carrier);

                    if (ride != 0) {
                        FastVecAdd(vars->velocity, vars->velocity, ride + 16);
                        FastVecScale(way, ride + 16, IntToFloat(n));
                        FastVecAdd(vars->carried_pos, vars->carried_pos, way);
                        FastVecAdd(vars->rest_pos, vars->rest_pos, way);
                    }
                }
                vars->velocity[2] += g_frame_time_sq * 10.8f * (float)(n >> 1);
            }
            break;
        }
    }
}

/* Sets rest_rot to a turn that stands on ground with this normal. The matrix made from it at the end is not used. */
void set_old_bolt_rest_rot(Moby *moby, float *normal) {
    float basis[16];
    float check[16];
    float side[4];
    float ahead[4];
    char *rest_rot = (char *)moby->pvars;
    side[1] = normal[2];
    side[2] = normal[0];
    side[0] = -normal[1];
    FastVecCross(side, normal, side);
    FastVecCross(ahead, side, normal);
    qcopy(basis, side);
    qcopy(basis + 4, ahead);
    qcopy(basis + 8, normal);
    clear_u64_value(basis + 12);
    rest_rot += 16; /* OldBoltVars.rest_rot */
    basis[15] = 1.0f;
    matrix_to_euler(basis, rest_rot);
    euler_to_matrix(check, (float *)rest_rot);
    check[15] = 42.0f;
}
extern short batalia_bolt_tilt_deg, batalia_bolt5_tilt_deg, batalia_bolt10_tilt_deg;
extern short batalia_bolt_lift, batalia_bolt5_lift, batalia_bolt10_lift;
extern short batalia_bolt_forward_offset, batalia_bolt5_forward_offset, batalia_bolt10_forward_offset;

/* Works out where a bolt is and how it is turned while it lies: tilted, a little above the ground, and turning both
   round itself and round its place, as far and as fast as its class wants. */
void get_old_bolt_pose(Moby *moby, float *pos, float *rot) {
    float own[16];
    float ground[16];
    float axis[4];
    float side[4];
    float along[4];
    float way[4];
    float part_a[4];
    float part_b[4];
    OldBoltVars *vars = (OldBoltVars *)moby->pvars;
    float tilt_degrees, lift, forward;
    float tilt;
    switch (moby->oclass) {
        case MOBY_CLASS_FIVE_BOLT_PICKUP:
            tilt_degrees = AS_FLOAT(batalia_bolt5_tilt_deg) * AS_FLOAT(batalia_bolt5_scale);
            lift = AS_FLOAT(batalia_bolt5_lift) * AS_FLOAT(batalia_bolt5_scale);
            forward = AS_FLOAT(batalia_bolt5_forward_offset) * AS_FLOAT(batalia_bolt5_scale);
            break;
        case MOBY_CLASS_TEN_BOLT_PICKUP:
            tilt_degrees = AS_FLOAT(batalia_bolt10_tilt_deg) * AS_FLOAT(batalia_bolt10_scale);
            lift = AS_FLOAT(batalia_bolt10_lift) * AS_FLOAT(batalia_bolt10_scale);
            forward = AS_FLOAT(batalia_bolt10_forward_offset) * AS_FLOAT(batalia_bolt10_scale);
            break;
        default:
            tilt_degrees = AS_FLOAT(batalia_bolt_tilt_deg) * AS_FLOAT(batalia_bolt_scale);
            lift = AS_FLOAT(batalia_bolt_lift) * AS_FLOAT(batalia_bolt_scale);
            forward = AS_FLOAT(batalia_bolt_forward_offset) * AS_FLOAT(batalia_bolt_scale);
            break;
    }
    euler_to_matrix(ground, &vars->rest_rot[0]);
    vec_scale_to_length(part_a, ground, -FastSin(vars->yaw));
    vec_scale_to_length(part_b, ground + 4, FastCos(vars->yaw));
    FastVecAdd(way, part_a, part_b);
    tilt = tilt_degrees * DEG_TO_RAD;
    vec_scale_to_length(part_a, way, FastCos(tilt));
    vec_scale_to_length(part_b, ground + 8, FastSin(tilt));
    FastVecAdd(axis, part_a, part_b);
    vec_scale_to_length(part_a, ground, -FastCos(vars->yaw));
    vec_scale_to_length(part_b, ground + 4, -FastSin(vars->yaw));
    FastVecAdd(along, part_a, part_b);
    FastVecCross(side, axis, along);
    vec_scale_to_length(part_a, side, FastCos(vars->roll));
    vec_scale_to_length(part_b, along, FastSin(vars->roll));
    FastVecAdd(own, part_a, part_b);
    vec_scale_to_length(part_a, side, -FastSin(vars->roll));
    vec_scale_to_length(part_b, along, FastCos(vars->roll));
    FastVecAdd(own + 4, part_a, part_b);
    qcopy(own + 8, axis);
    own[11] = 0.0f;
    clear_u64_value(own + 12);
    own[15] = 1.0f;
    matrix_to_euler(own, rot);
    rot[3] = 0.0f;
    vec_scale_to_length(part_a, ground + 8, lift);
    FastVecAdd(pos, vars->rest_pos, part_a);
    vec_scale_to_length(part_b, way, forward);
    FastVecAdd(pos, pos, part_b);
}
extern int truncate_float_to_s32(float);

extern char batalia_screen_projection_base[];
extern float bolt_pickup_quad_center_offset_along_moby_e0 SDATA(bolt_pickup_quad_center_offset_along_moby_e0);
extern float bolt_pickup_quad_center_offset_along_moby_c0 SDATA(bolt_pickup_quad_center_offset_along_moby_c0);

/* Draws the sparkle on an older bolt: a small picture that turns and adds its light. It grows with its alpha, and
   is smaller from far away. */
void draw_old_bolt_glint(Moby *moby) {
    OldBoltVars *vars = (OldBoltVars *)moby->pvars;
    if (vars->glint_is_on != 0) {
        long corners[4];
        int colours[4];
        int uv[4];
        float pos[4];
        float offset[4];
        float distance, size;
        char *screen;
        int x, y;
        long depth;
        int colour;
        qcopy(pos, &moby->pos);
        vec_scale_to_length(offset, &moby->rot_row2, bolt_pickup_quad_center_offset_along_moby_e0);
        FastVecAdd(pos, pos, offset);
        vec_scale_to_length(offset, &moby->rot_row0, bolt_pickup_quad_center_offset_along_moby_c0);
        FastVecAdd(pos, pos, offset);
        FastVecSub(pos, pos, batalia_camera_pos);
        distance = FastVecLength(pos);
        pos[3] = 1.0f;
        FastVecScale(pos, pos, 1024.0f);
        transform_vector(pos, pos, batalia_camera_pos - 256 /* the matrix from the world to the screen */);
        screen = batalia_screen_projection_base;
        FastVecScale(pos, pos, *(float *)(screen + 528) / pos[3]);
        x = truncate_float_to_s32(pos[0] * 16.0f) + GS_CENTRE;
        y = (truncate_float_to_s32(pos[1] * 16.0f) + GS_CENTRE) << 16;
        depth = (long)truncate_float_to_s32(pos[2] * 0.9997f + *(float *)(screen + 424)) << 32;
        if (distance > 16.0f)
            distance = 16.0f;
        else if (distance < 4.0f)
            distance = 4.0f;
        size = IntToFloat(((char *)vars)[123] /* the alpha of glint_colour */ + 16) * 0.015625f *
               (50.0f - distance * 2.5f);
        {
            float x0 = size * FastSin(vars->glint_angle);
            float y0 = size * FastCos(vars->glint_angle);
            float x1 = size * FastSin(FastAddRots(vars->glint_angle, DEG(90)));
            float y1 = size * FastCos(FastAddRots(vars->glint_angle, DEG(90)));
            float x2 = size * FastSin(FastAddRots(vars->glint_angle, DEG(270)));
            float y2 = size * FastCos(FastAddRots(vars->glint_angle, DEG(270)));
            float x3 = size * FastSin(FastAddRots(vars->glint_angle, DEG(180)));
            float y3 = size * FastCos(FastAddRots(vars->glint_angle, DEG(180)));
            uv[0] = 0;
            uv[1] = 512;
            uv[2] = 0x2000000;
            uv[3] = 0x2000200;
            colour = vars->u78.glint_colour;
            colours[3] = colour;
            colours[2] = colour;
            colours[1] = colour;
            colours[0] = colour;
            corners[3] = depth;
            corners[2] = depth;
            corners[1] = depth;
            corners[0] = depth;
            corners[0] += (truncate_float_to_s32(y0) << 20) + y;
            corners[0] += (truncate_float_to_s32(x0) << 4) + x;
            corners[1] += (truncate_float_to_s32(y1) << 20) + y;
            corners[1] += (truncate_float_to_s32(x1) << 4) + x;
            corners[2] += (truncate_float_to_s32(y2) << 20) + y;
            corners[2] += (truncate_float_to_s32(x2) << 4) + x;
            corners[3] += (truncate_float_to_s32(y3) << 20) + y;
            corners[3] += (truncate_float_to_s32(x3) << 4) + x;
        }
        VU1_addGSregister(GS_REG_ALPHA, GS_BLEND_ADD | GS_BLEND_FIXED(128));
        draw_screen_quad(corners, uv, colours, GetEffectTex(GLINT_TEXTURE), 1);
        VU1_addGSregister(GS_REG_ALPHA, GS_BLEND_MIX | GS_BLEND_FIXED(128));
    }
}

/* Builds a small gunship: a wheel with 8 pods, and three other parts. */
void spawn_small_gunship_parts(Moby *moby) {
    SmallGunshipVars *vars = (SmallGunshipVars *)moby->pvars;
    int i;
    Moby *small_part;
    Moby *side_part;
    Moby *gun;
    vars->parts[0].moby = moby;
    vars->parts[0].parent = 0;
    vars->parts[0].joint = 0;
    vars->parts[0].parent_joint = 0;
    vars->parts[3].moby = spawn_gunship_part(moby, SHIP_PART_WHEEL, 1, 0);
    vars->parts[3].parent = moby;
    vars->parts[3].joint = 1;
    vars->parts[3].parent_joint = 0;
    small_part = spawn_gunship_part(moby, SHIP_PART_445, 0, 2);
    vars->parts[1].moby = small_part;
    vars->parts[1].parent_joint = 2;
    vars->parts[1].parent = moby;
    vars->parts[1].joint = 0;
    small_part->scale = small_part->pclass->scale * 0.75f;
    side_part = spawn_gunship_part(moby, SHIP_PART_442, 1, 1);
    vars->parts[2].moby = side_part;
    vars->parts[2].parent = moby;
    vars->parts[2].joint = 1;
    vars->parts[2].parent_joint = 1;
    gun = spawn_gunship_part(side_part, SHIP_PART_441, 0, 0);
    vars->parts[4].moby = gun;
    vars->parts[4].parent = vars->parts[2].moby;
    vars->parts[4].joint = 0;
    vars->parts[4].parent_joint = 0;
    for (i = 0; i < WHEEL_PODS; i++) {
        int pod_joint = i + WHEEL_FIRST_POD_JOINT;
        vars->parts[5 + i].moby = spawn_gunship_part(vars->parts[3].moby, SHIP_PART_POD, 0, pod_joint);
        vars->parts[5 + i].parent = vars->parts[3].moby;
        vars->parts[5 + i].joint = 0;
        vars->parts[5 + i].parent_joint = pod_joint;
    }
}

/* Looks for hits on the parts of the small gunship, and counts points: 1 for the body, 2 for the wheel and the gun,
   4 for a pod; of all that are hit in one frame about the most. With each 8 points a pod comes off, the one that
   was hit or a random one; when there is none left the ship explodes. */
void process_small_gunship_part_hits(Moby *moby) {
    int hit_pod = 0;
    SmallGunshipVars *vars = (SmallGunshipVars *)moby->pvars;
    ShipPart *parts = vars->parts;
    ShipPart *part = parts;
    int i;
    int points = 0;
    int sound = -1;
    for (i = 0; i < 13; i++, part++) {
        Moby *m = part->moby;
        if (m != 0 && MobyGetHitMessage(m, HIT_FROM_MOBY, 0) != 0) {
            if (i < 3) {
                if (points <= 0) {
                    points = 1;
                    sound = 1;
                }
            } else if (i < 5) {
                if (points < 2) {
                    points = 2;
                    sound = 1;
                }
            } else {
                if (points < 4) {
                    points += 4;
                    hit_pod = i;
                    sound = 2;
                }
            }
            part->moby->hit_slot = MOBY_NO_HIT;
        }
    }
    vars->hits += points;
    if (vars->hits >= GUNSHIP_POD_HITS) {
        vars->hits = vars->hits % GUNSHIP_POD_HITS;
        if (hit_pod != 0) {
            ShipPart *pod = &parts[hit_pod];
            void *velocity = pod->moby->pvars;
            spawn_small_explosion(moby, &pod->moby->pos, -1, 2.0f, 13.0f);
            FastVecSub(velocity, &pod->moby->pos, &vars->parts[hit_pod].parent->pos);
            vec_scale_to_length(velocity, velocity, g_frame_time * 10.0f);
            pod->moby->state = SHIP_PART_FALLS;
            pod->moby = 0;
            return;
        } else {
            int start = truncate_float_to_s32(random_float_between(0.0f, 23.0f));
            ShipPart *first = parts;
            for (i = 0; i < WHEEL_PODS; i++) {
                int number = (i + start) % WHEEL_PODS + 5;
                ShipPart *pod;
                parts = &first[number];
                pod = parts;
                if (pod->moby != 0) {
                    void *velocity = pod->moby->pvars;
                    spawn_small_explosion(moby, &pod->moby->pos, -1, 2.0f, 13.0f);
                    FastVecSub(velocity, &pod->moby->pos, &vars->parts[number].parent->pos);
                    vec_scale_to_length(velocity, velocity, g_frame_time * 10.0f);
                    pod->moby->state = SHIP_PART_FALLS;
                    pod->moby = 0;
                    return;
                }
            }
            moby->state = SHIP_EXPLODES;
        }
    }
    if (sound >= 0)
        Moby_PlaySound(sound, 0, moby);
}

extern float shrub_part_spin_speed_degrees_gp SDATA(shrub_part_spin_speed_degrees_gp);

/* Moves the parts of a small gunship with it, as update_gunship_parts does for the large one, and turns its
   wheel. */
void update_small_gunship_parts(Moby *moby) {
    SmallGunshipVars *vars = (SmallGunshipVars *)moby->pvars;
    float part_pos[4], parent_pos[4], way[4];
    int i;
    for (i = 1; i < 13; i++) {
        Moby *part = vars->parts[i].moby;
        if (part != 0) {
            part->rot.z = moby->rot.z;
            moby_point_position(part, vars->parts[i].joint, part_pos);
            moby_point_position(vars->parts[i].parent, vars->parts[i].parent_joint, parent_pos);
            FastVecSub(way, parent_pos, part_pos);
            FastVecAdd(&part->pos, &part->pos, way);
        }
    }
    if (vars->parts[3].moby != 0) {
        vars->parts[3].moby->rot.x =
            FastAddRots(vars->parts[3].moby->rot.x, shrub_part_spin_speed_degrees_gp * DEG_TO_RAD * g_frame_time);
    }
    for (i = 1; i < 13; i++) {
        Moby *part = vars->parts[i].moby;
        if (part != 0)
            moby_build_matrix(part);
    }
}

extern void spawn_small_gunship_parts_v(Moby *) __asm__("func_L08_002E9B60");
extern void update_small_gunship_parts_v(Moby *) __asm__("func_L08_002E9F78");
extern s32 g_current_level_index_r2 __asm__("D_0015EE84") MACRO_ADDR;
extern u8 saved_mission_state_r2[] __asm__("D_0014C150");
extern LevelPath *batalia_path_table_r2[] __asm__("D_L08_001B0FB0");


extern void MobySpringTurn_r2(Moby *, f32, f32 *, f32, f32, f32) __asm__("func_L00_002592B0");

extern short small_gunships_stop SDATA(shrub_updates_disabled_gp);
extern short small_gunship_speed SDATA(shrub_path_speed_gp);
extern s32 batalia_game_mode MACRO_ADDR;
extern s64 batalia_cinematic_step;

#define SMALL_GUNSHIPS_STOP (*(s32 *)&small_gunships_stop)
#define SMALL_GUNSHIP_SPEED (*(f32 *)&small_gunship_speed)
#define CUTSCENE_STEP_SHIPS 0x200000000

/* Update of the two small gunships, which do the same as the large one (gunship_update_l08). A cutscene moves the
   first one ahead on its path, to where it can be seen (assumed).
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l08/gameplay/entities/002deee0.c, FUN_L08_002e8cd0. */
void small_gunship_update(Moby *moby) {
    SmallGunshipVars *vars = (SmallGunshipVars *)moby->pvars;
    PathWalk *route;
    Moby *cannon;
    Moby *rocket;
    Moby *rocket_ahead;
    BataliaCannonVars *cannon_vars;
    Vec4 point;
    Vec4 step;
    Vec4 muzzle;
    Vec4 velocity;
    s32 to;
    s32 next;
    s32 after;
    s32 i;
    s32 slot;
    f32 distance;
    f32 heading;
    f32 next_heading;
    f32 turn;
    f32 pitch;
    f32 yaw;

    if ((SMALL_GUNSHIPS_STOP) != 0) {
        return;
    }
    if (!voice_is_playing(moby, vars->sound)) {
        vars->sound = Moby_PlaySound(3, 4, moby);
    }
    switch (moby->state) {
        case SHIP_STARTS:
            if (saved_mission_state_r2[moby->mission + g_current_level_index_r2 * 16] == MISSION_DONE) {
                DeleteMoby(moby);
                return;
            }
            vars->attack.walk.path = batalia_path_table_r2[vars->attack.walk.path_number];
            vars->patrol.walk.path = batalia_path_table_r2[vars->patrol.walk.path_number];
            vars->fire_timer = truncate_float_to_s32(scale_by_frame_scale_sq(random_float_between(300.0f, 600.0f)));
            moby->flags |= MOBY_TAKES_HITS;
            qcopy(&moby->pos, &vars->patrol.walk.path->points[0]);
            spawn_small_gunship_parts_v(moby);
            moby->state = SHIP_PATROLS;
            moby->rot.z = fast_atan2(vars->patrol.walk.path->points[1].x - moby->pos.x,
                                     vars->patrol.walk.path->points[1].y - moby->pos.y);
            break;
        case SHIP_ATTACKS:
            to = (vars->attack.walk.point + vars->attack.walk.path->count + vars->attack.walk.state) %
                 vars->attack.walk.path->count;
            cannon = &batalia_mobys_r2[vars->cannon];
            MobySpringTurn_r2(moby,
                              fast_atan2(vars->attack.walk.path->points[to].x - moby->pos.x,
                                         vars->attack.walk.path->points[to].y - moby->pos.y),
                              &vars->turn_velocity, 0.004f, 0.3f, 0.02f);
            process_small_gunship_part_hits(moby);
            update_small_gunship_parts_v(moby);
            qcopy(&point, &vars->attack.walk.path->points[to]);
            if (fast_vec_dist(&moby->pos, &point) < 0.5f) {
                vars->attack.walk.point = to;
            }
            FastVecSub(&step, &point, &moby->pos);
            if (FastVecLength(&step) > SMALL_GUNSHIP_SPEED * g_frame_time_r) {
                vec_scale_to_length(&step, &step, SMALL_GUNSHIP_SPEED * g_frame_time_r);
            }
            FastVecAdd(&moby->pos, &moby->pos, &step);
            if (moby->command == 0) {
                break;
            }
            moby->command = 0;
            moby_point_position(vars->parts[4].moby, 1, &muzzle);
            pitch = random_float_between(DEG(10), DEG(30));
            yaw = FastAddRots(fast_atan2(cannon->pos.x - moby->pos.x, cannon->pos.y - moby->pos.y), DEG(180));
            yaw = FastAddRots(yaw, random_float_between(-DEG(15), DEG(45)));
            if (yaw > 0.0f && yaw < 0.34f) {
                yaw = 0.34f;
            } else if (yaw <= 0.0f && yaw > -0.34f) {
                yaw = -0.34f;
            }
            vec_scale_to_length(&velocity, &step, (SMALL_GUNSHIP_SPEED + SMALL_GUNSHIP_SPEED) * g_frame_time_r);
            rocket = spawn_rocket_435_projectile(&muzzle, cannon, &velocity, pitch, yaw);
            rocket->scale = rocket->pclass->scale / 5.0f;
            cannon_vars = (BataliaCannonVars *)cannon->pvars;
            for (slot = 0; slot < CANNON_ROCKETS; slot++) {
                if (cannon_vars->rockets[slot] == 0) {
                    cannon_vars->rockets[slot] = rocket;
                    break;
                }
            }
            break;
        case SHIP_PATROLS:
            route = &vars->patrol.walk;
            if (batalia_game_mode == GAME_MODE_CUTSCENE && vars->is_in_cutscene != 0 &&
                batalia_cinematic_step == CUTSCENE_STEP_SHIPS) {
                qcopy(&moby->pos, &route->path->points[15]);
                route->point = 15;
                moby->rot.z =
                    fast_atan2(route->path->points[11].x - moby->pos.x, route->path->points[11].y - moby->pos.y);
            }
            next = (route->point + 1) % route->path->count;
            after = (route->point + 2) % route->path->count;
            heading = fast_atan2(route->path->points[next].x - route->path->points[route->point].x,
                                 route->path->points[next].y - route->path->points[route->point].y);
            next_heading = fast_atan2(route->path->points[after].x - route->path->points[next].x,
                                      route->path->points[after].y - route->path->points[next].y);
            turn = FastSubRots(heading, next_heading);
            distance = fast_vec_dist(&moby->pos, &route->path->points[next]);
            distance /= fast_vec_dist(&route->path->points[route->point], &route->path->points[next]);
            moby->rot.z = FastAddRots(turn * distance, next_heading);
            qcopy(&point, &route->path->points[next]);
            if (fast_vec_dist(&moby->pos, &point) < 0.5f) {
                route->point = next;
            }
            FastVecSub(&step, &point, &moby->pos);
            if (FastVecLength(&step) > SMALL_GUNSHIP_SPEED * g_frame_time_r) {
                vec_scale_to_length(&step, &step, SMALL_GUNSHIP_SPEED * g_frame_time_r);
            }
            FastVecAdd(&moby->pos, &moby->pos, &step);
            update_small_gunship_parts_v(moby);
            if (!FastDecTimer(&vars->fire_timer)) {
                break;
            }
            vars->fire_timer = truncate_float_to_s32(scale_by_frame_scale_sq(random_float_between(300.0f, 600.0f)));
            moby_point_position(vars->parts[4].moby, 1, &muzzle);
            pitch = random_float_between(-DEG(30), -DEG(15));
            yaw = random_angle_radians();
            vec_scale_to_length(&velocity, &step, (SMALL_GUNSHIP_SPEED + SMALL_GUNSHIP_SPEED) * g_frame_time_r);
            rocket_ahead = spawn_rocket_435_projectile(&muzzle, 0, &velocity, pitch, yaw);
            if (rocket_ahead != 0) {
                rocket_ahead->rot.z = vars->parts[4].moby->rot.z;
                rocket_ahead->state = ROCKET_FLIES_ON;
                rocket_ahead->rot.y = 0.0f;
            }
            break;
        case SHIP_GOES_TO_ATTACK: {
            LevelPath *path;

            moby->state = SHIP_ATTACKS;
            path = vars->attack.walk.path;
            qcopy(&moby->pos, &path->points[0]);
            moby->rot.z = fast_atan2(path->points[1].x - moby->pos.x, path->points[1].y - moby->pos.y);
            update_small_gunship_parts_v(moby);
            break;
        }
        case SHIP_EXPLODES:
            for (i = 1; i < 13; i++) {
                Moby *part = vars->parts[i].moby;
                if (part != 0) {
                    Vec4 *drift = (Vec4 *)part->pvars;
                    spawn_small_explosion(moby, &part->pos, -1, 3.0f, 13.0f);
                    FastVecSub(drift, &part->pos, &moby->pos);
                    vec_scale_to_length(drift, drift, g_frame_time_r * 5.0f);
                    part->state = SHIP_PART_FALLS;
                    vars->parts[i].moby = 0;
                }
            }
            spawn_small_explosion(moby, &moby->pos, -1, 5.0f, 13.0f);
            DeleteMoby(moby);
            break;
    }
}

/* Builds the heavy gunship: a wheel with 8 pods, two pairs of parts at its sides, and three other parts. */
void spawn_heavy_gunship_parts(Moby *moby) {
    HeavyGunshipVars *vars = (HeavyGunshipVars *)moby->pvars;
    int i;
    Moby *small_part;
    Moby *side_part;
    Moby *mirrored;
    Moby *mirrored_plate;
    vars->parts[0].moby = moby;
    vars->parts[0].parent = 0;
    vars->parts[0].joint = 0;
    vars->parts[0].parent_joint = 0;
    vars->parts[3].moby = spawn_gunship_part(moby, SHIP_PART_WHEEL, 0, 0);
    vars->parts[3].parent = moby;
    vars->parts[3].joint = 0;
    vars->parts[3].parent_joint = 0;
    small_part = spawn_gunship_part(moby, SHIP_PART_445, 0, 2);
    vars->parts[1].moby = small_part;
    vars->parts[1].parent_joint = 2;
    vars->parts[1].parent = moby;
    vars->parts[1].joint = 0;
    small_part->scale = small_part->pclass->scale * 0.75f;
    side_part = spawn_gunship_part(vars->parts[3].moby, SHIP_PART_442, 1, 1);
    vars->parts[2].moby = side_part;
    vars->parts[2].parent = vars->parts[3].moby;
    vars->parts[2].joint = 1;
    vars->parts[2].parent_joint = 1;
    vars->parts[4].moby = spawn_gunship_part(side_part, SHIP_PART_441, 0, 0);
    vars->parts[4].parent = vars->parts[2].moby;
    vars->parts[4].joint = 0;
    vars->parts[4].parent_joint = 0;
    vars->parts[5].moby = spawn_gunship_part(moby, SHIP_PART_464, 0, 1);
    vars->parts[5].parent = moby;
    vars->parts[5].joint = 0;
    vars->parts[5].parent_joint = 1;
    mirrored = spawn_gunship_part(moby, SHIP_PART_464, 0, 1);
    vars->parts[6].moby = mirrored;
    vars->parts[6].parent = moby;
    vars->parts[6].joint = 0;
    vars->parts[6].parent_joint = 1;
    mirrored->flags |= MOBY_MIRRORED;
    vars->parts[7].moby = spawn_gunship_part(vars->parts[2].moby, SHIP_PART_465, 0, 0);
    vars->parts[7].parent = vars->parts[2].moby;
    vars->parts[7].joint = 0;
    vars->parts[7].parent_joint = 0;
    mirrored_plate = spawn_gunship_part(vars->parts[2].moby, SHIP_PART_465, 0, 0);
    vars->parts[8].moby = mirrored_plate;
    vars->parts[8].parent = vars->parts[2].moby;
    vars->parts[8].joint = 0;
    vars->parts[8].parent_joint = 0;
    mirrored_plate->flags |= MOBY_MIRRORED;
    for (i = 0; i < WHEEL_PODS; i++) {
        int pod_joint = i + WHEEL_FIRST_POD_JOINT;
        vars->parts[9 + i].moby = spawn_gunship_part(vars->parts[3].moby, SHIP_PART_POD, 0, pod_joint);
        vars->parts[9 + i].parent = vars->parts[3].moby;
        vars->parts[9 + i].joint = 0;
        vars->parts[9 + i].parent_joint = pod_joint;
    }
}

/* Looks for hits on the parts of the heavy gunship, and counts points: 1 for the body, 2 for the wheel, the gun and
   the plates, 4 for a pod; of all that are hit in one frame about the most. With each 12 points a pod comes off,
   the one that was hit or a random one; when there is none left the ship explodes.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l08/gameplay/entities/002deee0.c, FUN_L08_002e9758. */
void process_heavy_gunship_part_hits(Moby *moby) {
    int hit_pod = 0;
    HeavyGunshipVars *vars = (HeavyGunshipVars *)moby->pvars;
    ShipPart *parts = vars->parts;
    ShipPart *part = parts;
    int i;
    int points = 0;
    int sound = -1;
    for (i = 0; i < 17; i++, part++) {
        Moby *m = part->moby;
        if (m != 0 && MobyGetHitMessage(m, HIT_FROM_MOBY, 0) != 0) {
            if (i < 3) {
                if (points <= 0) {
                    points = 1;
                    sound = 1;
                }
            } else if (i < 9) {
                if (points < 2) {
                    points = 2;
                    sound = 1;
                }
            } else {
                if (points < 4) {
                    points += 4;
                    hit_pod = i;
                    sound = 2;
                }
            }
            part->moby->hit_slot = MOBY_NO_HIT;
        }
    }
    vars->hits += points;
    if (vars->hits >= HEAVY_GUNSHIP_POD_HITS) {
        vars->hits = vars->hits % HEAVY_GUNSHIP_POD_HITS;
        if (hit_pod != 0) {
            ShipPart *pod = &parts[hit_pod];
            void *velocity = pod->moby->pvars;
            spawn_small_explosion(moby, &pod->moby->pos, -1, 2.0f, 13.0f);
            FastVecSub(velocity, &pod->moby->pos, &vars->parts[hit_pod].parent->pos);
            vec_scale_to_length(velocity, velocity, g_frame_time * 10.0f);
            pod->moby->state = SHIP_PART_FALLS;
            pod->moby = 0;
            return;
        } else {
            int start = truncate_float_to_s32(random_float_between(0.0f, 23.0f));
            ShipPart *first = parts;
            for (i = 0; i < WHEEL_PODS; i++) {
                int number = (i + start) % WHEEL_PODS + 9;
                ShipPart *pod;
                parts = &first[number];
                pod = parts;
                if (pod->moby != 0) {
                    void *velocity = pod->moby->pvars;
                    spawn_small_explosion(moby, &pod->moby->pos, -1, 2.0f, 13.0f);
                    FastVecSub(velocity, &pod->moby->pos, &vars->parts[number].parent->pos);
                    vec_scale_to_length(velocity, velocity, g_frame_time * 10.0f);
                    pod->moby->state = SHIP_PART_FALLS;
                    pod->moby = 0;
                    return;
                }
            }
            moby->state = SHIP_EXPLODES;
        }
    }
    if (sound >= 0)
        Moby_PlaySound(sound, 0, moby);
}

extern float heavy_gunship_part_spin_speed_degrees_gp SDATA(heavy_gunship_part_spin_speed_degrees_gp);

/* Moves the parts of the heavy gunship with it, as update_gunship_parts does for the large one, and turns its
   wheel. The mirrored parts get their matrix turned round. */
void update_heavy_gunship_parts(Moby *moby) {
    HeavyGunshipVars *vars = (HeavyGunshipVars *)moby->pvars;
    float part_pos[4], parent_pos[4], way[4];
    int i;
    for (i = 1; i < 17; i++) {
        Moby *part = vars->parts[i].moby;
        if (part != 0) {
            part->rot.z = moby->rot.z;
            moby_point_position(part, vars->parts[i].joint, part_pos);
            moby_point_position(vars->parts[i].parent, vars->parts[i].parent_joint, parent_pos);
            FastVecSub(way, parent_pos, part_pos);
            FastVecAdd(&part->pos, &part->pos, way);
        }
    }
    if (vars->parts[3].moby != 0) {
        vars->parts[3].moby->rot.x = FastAddRots(vars->parts[3].moby->rot.x,
                                                 heavy_gunship_part_spin_speed_degrees_gp * DEG_TO_RAD * g_frame_time);
    }
    for (i = 1; i < 17; i++) {
        Moby *part = vars->parts[i].moby;
        if (part != 0) {
            moby_build_matrix(part);
            part = vars->parts[i].moby;
            if (part->flags & MOBY_MIRRORED) {
                FastVecScale(&part->rot_row1, &part->rot_row1, -1.0f);
            }
        }
    }
}
