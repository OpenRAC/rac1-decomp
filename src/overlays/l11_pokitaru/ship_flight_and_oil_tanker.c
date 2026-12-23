/* The flight in the jet over Pokitaru (level 11) and what the hero meets there: the jet with its picture of dials and
   targets, the oil tankers, the drops that the tankers lose, and the Blarg ships that come after the hero. Also here:
   the Puffoids, the boards that fold out, the energy sphere of the Psytcopus, a prop that breaks, and the skill point
   for a cleared group. docs/game/pokitaru.md tells how they belong together. src/game/system/space.c has the hero's own
   ship, which takes them from planet to planet. Starts at 0x00312BD8 (was vendor_00312BD8.c).

   In this file, in order:
     The jet: display and weapons: draw_ship_radar_moby_icon
     The jet: flight: update_player_ship_flight
     Puffoids: puffoid_update
     Boards that fold out: two_door_gate_update
     Oil tankers: oil_tanker_front_update
     Energy sphere of the Psytcopus: energy_sphere_1297_update
     Blarg ships: FlyingCraftUpdate
     Skill point for a cleared group: cleared_group_dialogue_update
     Drops of the oil tankers: tanker_drop_update
     Lamp of the resort, and strips of the green pool: Pokitaru_BreakOnHitUpdate */
#include "common.h"
#include "enums/game_mode.h"
#include "enums/occlusion.h"
#include "enums/item_id.h"
#include "enums/text_id.h"
#include "structs/hit_message.h"
#include "callees.h"
#include "structs/records.h"
#include "include_asm.h"
#include "structs/pad.h"
#include "structs/vector.h"
#include "structs/hero.h"
#include "structs/moby.h"
#include "overlays/shared/effect_particle_updates.h"
#include "overlays/shared/hero_animation_slots.h"
#include "overlays/shared/moby_ground_collision.h"
#include "overlays/shared/moby_path_and_manipulators.h"
#include "overlays/shared/move_control_and_clear_path.h"
#include "asm_functions/level_08.h"
#include "asm_functions/shared_levels.h"
#include "data/level_11.h"
#include "game/math/fastfunc.h"
#include "game/ui/hud.h"
#include "game/moby/mobyutil.h"
#include "overlays/shared/camera_modes_and_scripts.h"
#include "overlays/shared/moby_frame_packet.h"
#include "overlays/shared/sound_playback.h"
#include "enums/moby_class.h"
#include "enums/hero_state.h"
#include "asm_functions/executable.h"
#include "game/moby/mobyfunc.h"
#include "game/render/draw.h"
#include "overlays/shared/hero_idle_and_animation.h"
#include "game/audio/sound.h"
#include "overlays/shared/hero_steering_and_tilt.h"
#include "game/render/vuchain.h"
#include "game/system/stub.h"
#include "overlays/shared/alpha_fade_particle_updates.h"
#include "overlays/shared/nanotech_ball_and_suck_cannon.h"
#include "game/render/partupd.h"
#include "overlays/shared/music_track_requests.h"
#include "overlays/shared/homing_missile_and_water_sheet.h"
#include "overlays/l11_pokitaru/hero_idle_animation.h"
#include "asm_functions/level_11.h"
#include "overlays/l11_pokitaru/resort_owner_and_water.h"
#include "game/ui/help.h"
#include "overlays/shared/moby_drops_and_death.h"
#include "core/libc/printf_rand.h"
#include "enums/cheat.h"
#include "pvars/blarg_ship.h"
#include "pvars/jet_fighter.h"
#include "pvars/pokitaru.h"
#include "structs/gs.h"
#include "structs/collision.h"
#include "structs/color_fade.h"
#include "structs/cuboid.h"
#include "structs/display.h"
#include "structs/gs_packet.h"
#include "structs/hit_response.h"
#include "structs/knockback.h"
#include "structs/manipulator.h"
#include "structs/moby_anim.h"
#include "structs/moby_motion.h"
#include "structs/moby_ride.h"
#include "structs/particle.h"
#include "structs/path.h"
#include "structs/suck_record.h"
#include "structs/target_info.h"
#include "structs/target_lock.h"
#include "structs/usage_stats.h"
#include "structs/voice.h"
#include "enums/help_record.h"
#include "structs/radar.h"
#include "structs/palette.h"
#include "overlays/shared/frame_counts.h"
extern char g_controller_state[];
extern char g_controller_state[]; /* a PadState */
extern unsigned char g_hero[]; /* a Hero */
extern MoveUsage usage_stats[];
extern int frame_size;
extern char gSkillPoints[];
extern ScreenExtent g_screen_extent;
extern MoveUsage help_records[];
extern int pad0_pressed;
extern unsigned char saved_mission_state[][16] NOT_SDA;

#define HERO ((Hero *)g_hero)

/* A list of mobys in pokitaru_moby_groups: indices, and the last one has the top bit */
#define GROUP_INDEX 0x7FFF

extern char *activate_listed_blarg_ship(int group);

extern int truncate_float_to_s32(float);

extern unsigned char gCheats[] MACRO_ADDR;

extern RadarIconPicture l11_ship_radar_icon_definitions[];

/* The radar: 7 metres are a pixel, its rim is RADAR_RADIUS from the middle, and marks fade near it. */
#define RADAR_SCALE 0.142857149f
#define RADAR_RADIUS 46.0f
#define RADAR_FADE 8.0f

/* ---- The jet: display and weapons ---- */

/* Draws the mark of a moby on the radar. `rot` is the camera's: forward is up on the radar, also when the jet flies
   upside down. */
void draw_ship_radar_moby_icon(float *rot, float *from, Moby *moby, int icon, long color) {
    float turn[4];
    float matrix[16];
    float delta[4];
    float pos[4];
    float distance;
    float side;
    int x, y;
    RadarIconPicture *mark;

    qzero(turn);
    turn[2] = rot[2];
    if (rot[1] > DEG(90) || rot[1] < -DEG(90)) {
        turn[2] = -turn[2];
    }
    turn[2] = FastSubRots(DEG(90), turn[2]);
    euler_to_matrix(matrix, turn);
    FastVecSub(delta, &moby->pos, from);
    delta[2] = 0.0f;
    transform_vector(pos, delta, matrix);
    FastVecScale(pos, pos, RADAR_SCALE);
    distance = FastVecLength(pos);
    side = 1.0f;
    if (gCheats[CHEAT_MIRRORED_LEVELS] != 0) {
        side = -1.0f;
    }
    x = truncate_float_to_s32(side * pos[0]);
    y = truncate_float_to_s32(-pos[1]);
    if (distance < RADAR_RADIUS) {
        if (distance > RADAR_RADIUS - RADAR_FADE) {
            float alpha;
            distance = RADAR_RADIUS - distance;
            alpha = IntToFloat(((unsigned long)color >> 24) & 0xFF) * distance;
            color &= 0xFFFFFF;
            color = (truncate_float_to_s32(alpha * (1.0f / RADAR_FADE)) << 24) | color;
        }
        mark = &l11_ship_radar_icon_definitions[icon];
        y -= 80;
        y += frame_size;
        x += 432;
        DrawTexturedQuad(x - mark->x, y - mark->y, mark->width, mark->height, mark->u, mark->v, mark->width,
                         mark->height, color, GetEffectTex(mark->texture));
    }
}

extern Moby *pokitaru_mobys MACRO_ADDR;
extern void count_tankers(void *, void *, void *);
extern float compute_ship_target_reticle_distance_squared(void *, void *);
extern int collect_oil_tanker_chain_mobys(Moby *moby, void **out);

/* The squared distance on the screen, in pixels, from which a rocket can lock on */
#define LOCK_RANGE 1000.0f
#define OUT_OF_RANGE 10000.0f
/* A tanker with its links */
#define TANKER_MOBYS 12

/* Returns what the rockets of the jet should aim at: the target they have while that is near the reticle, else the
   link of a tanker that is nearest to it. The front of a tanker is never a target. Also counts the tankers. */
void *select_ship_lock_on_target(void *moby, char *vars, int unused, int unused2, void *current) {
    void *best = 0;
    float best_distance = LOCK_RANGE;
    short *entry;
    void *tanker[TANKER_MOBYS];
    count_tankers(moby, &((JetFighterVars *)vars)->targets_left, &((JetFighterVars *)vars)->targets_visible);
    if (current != 0) {
        if (compute_ship_target_reticle_distance_squared(moby, current) < best_distance)
            return current;
    }
    entry = pokitaru_moby_groups[((JetFighterVars *)vars)->target_group];
    if (entry == 0)
        return 0;
    do {
        Moby *target = (Moby *)(((*(unsigned short *)entry & GROUP_INDEX) << 8) + (int)pokitaru_mobys);
        if ((s8)target->state >= 0) {
            int count = collect_oil_tanker_chain_mobys(target, tanker);
            int i;
            for (i = 1; i < count; i++) {
                float distance = compute_ship_target_reticle_distance_squared(moby, tanker[i]);
                if (distance < best_distance) {
                    best = tanker[i];
                    best_distance = distance;
                }
            }
        }
    } while (*entry++ >= 0);
    return best;
}

extern char pokitaru_camera_lateral_axis[]; /* the side axis of the camera, matrix[1] of its CameraSystem */

/* How far a target is from the reticle on the screen, squared, in pixels; OUT_OF_RANGE when it is not in the square
   round it. That goes 28 pixels past the target on each side: the size comes from a point beside the target. */
float compute_ship_target_reticle_distance_squared(void *jet, void *target_moby) {
    Moby *moby = jet;
    Moby *target = target_moby;
    JetFighterVars *vars = (JetFighterVars *)moby->pvars;
    if (target->visible != 0) {
        char edge[16];
        int x, y, edge_x, edge_y;
        int dx, dy, reach;
        project_world_point_to_screen_pixels(&target->pos, &x, &y, 0);
        dx = x - vars->reticle_x;
        dy = y - vars->reticle_y;
        if (dx < 0)
            dx = -dx;
        if (dy < 0)
            dy = -dy;
        qcopy(edge, pokitaru_camera_lateral_axis);
        FastVecScale(edge, pokitaru_camera_lateral_axis, target->bsphere.w / 1280.0f);
        FastVecAdd(edge, edge, &target->pos);
        project_world_point_to_screen_pixels(edge, &edge_x, &edge_y, 0);
        edge_x = edge_x - x;
        edge_y = edge_y - y;
        reach = truncate_float_to_s32(square_root(IntToFloat(edge_x * edge_x + edge_y * edge_y))) + 28;
        if (dx < reach && dy < reach)
            return (float)(dx * dx + dy * dy);
    }
    return OUT_OF_RANGE;
}

/* Counts the tankers that are left, and those of them that are drawn. */
void count_tankers(void *jet, void *left, void *visible) {
    JetFighterVars *vars = (JetFighterVars *)((Moby *)jet)->pvars;
    int group = vars->target_group;
    short *entry;
    *(unsigned short *)left = 0;
    *(unsigned short *)visible = 0;
    entry = pokitaru_moby_groups[group];
    if (entry == 0)
        return;
    do {
        int index = *(unsigned short *)entry & GROUP_INDEX;
        if ((s8)pokitaru_mobys[index].state >= 0) {
            (*(unsigned short *)left)++;
            if (pokitaru_mobys[index].visible != 0) {
                (*(unsigned short *)visible)++;
            }
        }
    } while (*entry++ >= 0);
}

extern float pokitaru_camera_rot[];
/* camera_position: the vector before pokitaru_camera_rot */
#define CAMERA_POS (pokitaru_camera_rot - 4)
/* The count of a target: lock_fade_frames (100) while the mark closes in, and it has locked. The lock_hold_frames (500)
   after that change nothing: a target stays one as long as it is near the reticle. */
extern int lock_hold_frames SDATA(lock_hold_frames);
extern int lock_fade_frames SDATA(lock_fade_frames);

/* KEPT: called with 9 arguments here. */
extern Moby *select_ship_lock_on_target_v(float, void *, char *, float *, float *, float, float, Moby *,
                                          int) __asm__("func_L11_00312E10");

/* KEPT: as another type here. */
extern Hero hero __asm__("D_0013F450");

/* Each frame: drops a target that is gone, looks for a new one, and starts the count again when it is another one. With
   no rockets there is no target.
   BUG: then the tankers are not counted either (select_ship_lock_on_target does that), so the flight cannot be won
   until the jet has rockets again (assumed: it is not meant). */
void update_ship_lock_on_target(void *jet, JetFighterVars *vars) {
    float rot[4];
    float angle = DEG(11.25);
    Moby *target;
    if (hero.ship_ammo == 0) {
        vars->target = 0;
    } else {
        Moby *current = vars->target;
        if (current != 0) {
            unsigned char state = current->state;
            if (state == MOBY_FREE) {
                vars->target = 0;
            } else if (state == MOBY_DELETED) {
                vars->target = 0;
            }
        }
        qcopy(rot, pokitaru_camera_rot);
        /* it gets more arguments than it has: the jet of the fleet (level 17) uses them */
        target =
            select_ship_lock_on_target_v(angle, jet, (char *)vars, CAMERA_POS, rot, angle, 255.0f, vars->target, 0);
        if (target != vars->target) {
            int frames = lock_hold_frames + lock_fade_frames;
            vars->target = target;
            vars->lock_timer = frames;
        } else if (target != 0) {
            fast_dec_timer(&vars->lock_timer);
        }
    }
}

extern int g_current_level_index MACRO_ADDR;
extern char help_stats_base[];
extern int gameplay_event_frame_count MACRO_ADDR;
extern int pokitaru_frame_count MACRO_ADDR;
extern char ship_hud_missile_pip[]; /* the shape of a rocket */
extern int ship_hud_clut_backup[];
extern short ship_hud_clut; /* KEPT: a pointer, declared as a short for the same code */

/* Textures of the picture */
enum JetHudTexture {
    TEX_RETICLE_DOT = 8,
    TEX_RETICLE = 17,
    TEX_RETICLE_2 = 18,
    TEX_RADAR = 60,
    TEX_RADAR_2 = 61,
    TEX_RADAR_MARKS = 62
};

#define FRONT_DEPTH 0xFFFFF3
#define RETICLE_COLOR 0xFF20FF20

/* The entries of a palette with 256 colours are stored in blocks of 32: 8 to 15 and 16 to 23 have changed places. */
#define CLUT_ENTRY(n) (((n) & 0xE7) | (((n) & 0x10) >> 1) | (((n) & 8) << 1))

/* Draws the picture over the flight: the radar with the tankers, the rockets that are left, the reticle, and the mark
   round the target, which closes in and turns, then blinks once it has locked. Shows the hints about low health, no
   rockets and unused rockets. The health bar is one image whose palette entries stand for its places: the ones past the
   health become black, and shown_hp takes a fifth of the way each frame, at most 1. */
void draw_ship_hud(Moby *moby) {
    JetFighterVars *vars = (JetFighterVars *)moby->pvars;
    ScreenExtent *screen;
    short *entry;
    Hero *pilot;
    Hero *pilot2;
    void *tanker[TANKER_MOBYS];
    int screen_x;
    int screen_y;
    int tex;
    int i;
    unsigned char max;
    unsigned char alpha;
    int j;
    int x;
    int y;
    int reticle_x;
    int reticle_y;
    int red;
    int bar;
    int from;
    int to;
    int idx;
    int per;
    float t;
    float scale;
    float strength;
    float step;
    float size;

    VU1_addGSregister(GS_REG_ALPHA, GS_BLEND_MIX | GS_BLEND_FIXED(128));
    DrawTexturedQuad(368, (screen = &g_screen_extent, screen->height) - 144, 128, 128, 0, 0, 128, 128, 0x70808080,
                     GetEffectTex64(TEX_RADAR));
    DrawTexturedQuad(368, screen->height - 144, 128, 128, 0, 0, 128, 128, 0x70808080, GetEffectTex64(TEX_RADAR_2));
    VU1_addGSregister(GS_REG_ALPHA, GS_BLEND_ADD | GS_BLEND_FIXED(128));
    GetEffectTex(TEX_RADAR_MARKS);
    entry = pokitaru_moby_groups[vars->target_group];
    if (entry != 0) {
        do {
            Moby *target = (Moby *)(((*(unsigned short *)entry & GROUP_INDEX) << 8) + (int)pokitaru_mobys);
            if ((s8)target->state >= 0) {
                int count = collect_oil_tanker_chain_mobys(target, tanker);
                int k;
                for (k = 0; k < count; k++) {
                    draw_ship_radar_moby_icon(pokitaru_camera_rot, CAMERA_POS, tanker[k], 0, 0x75808080);
                }
            }
        } while (*entry++ >= 0);
    }
    /* the rockets, in two columns */
    y = 64;
    x = 24;
    pilot = HERO;
    i = 0;
    if (pilot->ship_ammo_max != 0) {
        do {
            pilot2 = HERO;
            if (i < pilot2->ship_ammo) {
                append_scaled_screen_triangle_strip(ship_hud_missile_pip, 25, x, y, FRONT_DEPTH, 0x50008F00, 0.5f);
            } else {
                append_scaled_screen_triangle_strip(ship_hud_missile_pip, 25, x, y, FRONT_DEPTH, 0x20004F00, 0.5f);
            }
            max = pilot2->ship_ammo_max;
            if (i == max >> 1) {
                y = 46;
                x += 30;
            }
            y += 18;
            i++;
        } while (i < max);
    }
    reticle_x = vars->reticle_x;
    reticle_y = vars->reticle_y;
    tex = GetEffectTex(TEX_RETICLE);
    append_rotated_sprite_quad(reticle_x, reticle_y, 40.0f, 40.0f, 0.0f, 63, 63, tex, FRONT_DEPTH, RETICLE_COLOR, 0, 0,
                               0.5f, 0.5f);
    tex = GetEffectTex(TEX_RETICLE_2);
    append_rotated_sprite_quad(reticle_x, reticle_y, 40.0f, 40.0f, 0.0f, 63, 63, tex, FRONT_DEPTH, RETICLE_COLOR, 0, 0,
                               0.5f, 0.5f);
    tex = GetEffectTex(TEX_RETICLE_DOT);
    append_rotated_sprite_quad(reticle_x, reticle_y, 10.0f, 10.0f, 0.0f, 31, 31, tex, FRONT_DEPTH, RETICLE_COLOR, 0, 0,
                               0.5f, 0.5f);
    update_ship_lock_on_target(moby, vars);
    if (vars->target != 0) {
        project_world_point_to_screen_pixels(&vars->target->pos, &screen_x, &screen_y, 0);
        if (vars->lock_timer > lock_hold_frames) {
            t = IntToFloat(vars->lock_timer - lock_hold_frames);
            t = t / IntToFloat(lock_fade_frames);
            strength = 2.0f * (1.0f - t);
            scale = t * 5.0f + 1.0f;
            if (strength > 1.0f)
                strength = 1.0f;
            alpha = truncate_float_to_s32(strength * 96.0f);
            draw_quarter_turn_textured_quads(IntToFloat(screen_x), IntToFloat(screen_y), scale,
                                             normalize_angle(IntToFloat(pokitaru_frame_count) / 30.0f), 0, 255, 0,
                                             alpha);
            vars->locked_target = 0;
        } else {
            red = 255;
            if ((vars->lock_timer / scale_ticks(20)) & 1)
                red = 0;
            draw_quarter_turn_textured_quads(IntToFloat(screen_x), IntToFloat(screen_y), 1.0f, 0.0f, 255, red, 0, 96);
            vars->locked_target = vars->target;
        }
    }
    {
        Hero *pilot = HERO;
        if (pilot->ship_hp < pilot->ship_hp_max * 0.25f) {
            int count = help_records[HELP_RECORD_SHOOT_FOR_HEALTH].count;
            if (count == 0) {
                help_request(HELP_SHOOT_FOR_HEALTH, HELP_RECORD_SHOOT_FOR_HEALTH);
            } else if (count < 2) {
                vars->low_hp_frames += 1;
                if (vars->low_hp_frames > scale_ticks(1800)) {
                    help_request(HELP_SHOOT_FOR_HEALTH, HELP_RECORD_SHOOT_FOR_HEALTH);
                }
            }
        } else if (vars->low_hp_frames != 0) {
            if (help_records[HELP_RECORD_SHOOT_FOR_HEALTH].count < 65535) {
                help_records[HELP_RECORD_SHOOT_FOR_HEALTH].count++;
            }
            per = 600;
            if (scale_ticks(gameplay_event_frame_count) / per > help_records[HELP_RECORD_SHOOT_FOR_HEALTH].last_time) {
                help_records[HELP_RECORD_SHOOT_FOR_HEALTH].last_time =
                    scale_ticks(gameplay_event_frame_count) / USAGE_TIME_UNIT;
            }
            help_records[HELP_RECORD_SHOOT_FOR_HEALTH].level_mask =
                help_records[HELP_RECORD_SHOOT_FOR_HEALTH].level_mask | (1 << g_current_level_index) | USAGE_ANYWHERE;
            vars->low_hp_frames = 0;
        }
    }
    fast_dec_timer(&vars->ammo_hint_timer);
    {
        Hero *pilot = HERO;
        if ((pilot->ship_ammo < 5 && help_records[HELP_RECORD_SHOOT_FOR_MISSILES].count == 0) ||
            (pilot->ship_ammo == 0 && help_records[HELP_RECORD_SHOOT_FOR_MISSILES].count < 2 &&
             vars->ammo_hint_timer == 0)) {
            help_request(HELP_SHOOT_FOR_MISSILES, HELP_RECORD_SHOOT_FOR_MISSILES);
            vars->ammo_hint_timer = scale_ticks(1200);
        }
    }
    if (help_records[HELP_RECORD_JET_MISSILES].count == 0) {
        if ((vars->no_missile_frames)++ > scale_ticks(3600)) {
            help_request(HELP_JET_MISSILES, HELP_RECORD_JET_MISSILES);
        }
    }
    if (moby->state == JET_WINS) {
        FontPrintCenterLarge(256, 200, 0x80005080L, msg_string(TEXT_MISSION_COMPLETED), 17);
    }
    {
        Hero *pilot = HERO;
        step = pilot->ship_hp - vars->shown_hp;
        step *= 0.2f;
        size = absolute_float(step);
        if (size > 1.0f)
            step /= size;
        vars->shown_hp += step;
        bar = truncate_float_to_s32(vars->shown_hp * 251.0f / pilot->ship_hp_max) + 2;
        if (bar > 253)
            bar = 253;
        if (bar < 2)
            bar = 2;
        from = vars->shown_bar <= bar ? vars->shown_bar : bar;
        to = vars->shown_bar < bar ? bar : vars->shown_bar;
        for (j = from; j <= to; j++) {
            idx = CLUT_ENTRY(j);
            if (j < bar) {
                (*(int **)&ship_hud_clut)[idx] = ship_hud_clut_backup[idx];
            } else {
                (*(int **)&ship_hud_clut)[idx] = 0x80000000;
            }
        }
        vars->shown_bar = bar;
    }
}

/* KEPT: floats, declared as shorts for the same code */
extern float ship_shot_speed_gp SDATA(ship_shot_speed_gp);
extern int l11_ship_shot_cooldown_frames SDATA(l11_ship_shot_cooldown_frames);
/* KEPT: as another type here. */
extern short ship_speed_scale_d __asm__("D_L11_00162120");
extern unsigned char pad_globals_base[];
/* The same as g_controller_state */
#define PAD ((PadState *)g_controller_state)

#define SHOT_RANGE 200.0f
#define RETICLE_DISTANCE 23.0f
#define LOCK_HOLD_FRAMES 500 /* what lock_hold_frames is */

/* Fires the guns of the jet while Square or L1 is held, from the two muzzles in turn, and puts the reticle where they
   aim. Adapted from Lombyte's project (GPL-3.0) for PAL: overlays/l11/gameplay_vendor_0030c788.c, FUN_L11_003125a8. */
void update_ship_shot_firing_and_reticle(Moby *moby, JetFighterVars *vars, float yaw, float pitch) {
    char velocity[16];
    char muzzle[16];
    char ahead[16];
    char aim[16];

    BuildSphericalOffset((f32 *)velocity, ship_shot_speed_gp * *(float *)&ship_speed_scale_d, yaw, pitch);
    FastVecAdd(velocity, velocity, vars);
    if (fast_dec_timer(&vars->shot_cooldown) && (PAD->raw_held & (PAD_SQUARE | PAD_L1))) {
        vec_scale_to_length(ahead, velocity, 2.2f);
        moby_point_position(moby, 3 + (vars->shot_muzzle & 1), muzzle);
        FastVecAdd(muzzle, muzzle, ahead);
        spawn_fighter_jet_missile(moby, (float *)velocity, (float *)muzzle, SHOT_RANGE, -1.0f);
        vars->shot_cooldown = l11_ship_shot_cooldown_frames;
        vars->shot_muzzle ^= 1;
        Moby_PlaySound(3, 0, moby);
    }
    vec_scale_to_length(velocity, velocity, RETICLE_DISTANCE);
    FastVecAdd(aim, velocity, &moby->pos);
    project_world_point_to_screen_pixels(aim, &vars->reticle_x, &vars->reticle_y, 0);
}

extern float ship_rocket_speed_gp SDATA(ship_rocket_speed_gp);
extern float ship_speed_scale SDATA(ship_speed_scale);
extern int l11_ship_rocket_cooldown_frames SDATA(l11_ship_rocket_cooldown_frames);

/* Fires a rocket with Circle or R1 when one is left: from the four launchers in turn, at the target if it has locked.
   It flies for 5 seconds at most. */
void try_fire_ship_projectile(Moby *moby, JetFighterVars *vars) {
    if (fast_dec_timer(&vars->rocket_cooldown) && (PAD->raw_held & (PAD_CIRCLE | PAD_R1))) {
        Hero *pilot = HERO;
        if (pilot->ship_ammo != 0) {
            char pos[16];
            char step[16];
            Moby *target = 0;
            int launcher = (vars->rocket_muzzle + 1) & 3;
            vars->rocket_muzzle = launcher;
            moby_point_position(moby, launcher + 7, pos);
            vec_scale_to_length(step, vars, 0.3f);
            FastVecAdd(pos, pos, step);
            if (vars->target != 0 && !(LOCK_HOLD_FRAMES < vars->lock_timer))
                target = vars->target;
            if (spawn_ship_rocket(moby, pos, target, &moby->rot, ship_rocket_speed_gp * ship_speed_scale,
                                  scale_ticks(300))) {
                Moby_PlaySound(2, 0, moby);
                pilot->ship_ammo -= 1;
                vars->rocket_cooldown = l11_ship_rocket_cooldown_frames;
            }
        }
    }
}

/* ---- The jet: flight ---- */

typedef struct Matrix3 {
    float m[3][4];
} __attribute__((aligned(16))) Matrix3;

/* What the last collision test hit: a CollisionHit, seen from its start */
extern CollisionHit pokitaru_coll_hit;
#define JET_HIT pokitaru_coll_hit
#define JET_HIT_MOBY ((Moby *)JET_HIT.moby)

extern float g_frame_time MACRO_ADDR;
extern float g_frame_time_sq MACRO_ADDR;
extern float pokitaru_zero_vec[] MACRO_ADDR;
extern float pokitaru_view_tan_half_fov[];

/* The first two versions have two places for the camera; Left goes from one to the other. Later ones still have the
   numbers of the second, behind those of the first, and nothing reads them. */
#if defined(VERSION_US) || defined(VERSION_PAL_V1)
#define JET_HAS_TWO_VIEWS
#undef ship_boost_speed
#undef ship_boost_accel
#undef ship_slowdown_rate
#undef ship_steer_start_frames
#undef ship_bounce_yaw_scale
#undef ship_bounce_pitch_scale
#undef ship_pitch_rate
#undef ship_yaw_rate
#undef ship_alt_pitch_rate
#undef ship_alt_yaw_rate
#undef ship_camera_back_offset
#undef ship_camera_up_offset
#endif
#if defined(VERSION_US)
#define ship_boost_speed D_U_L11_00161FF8
#define ship_boost_accel D_U_L11_00161FFC
#define ship_slowdown_rate D_U_L11_00162000
#define ship_steer_start_frames D_U_L11_00162004
#define ship_bounce_yaw_scale D_U_L11_00162008
#define ship_bounce_pitch_scale D_U_L11_0016200C
#define ship_pitch_rate D_U_L11_00162014
#define ship_yaw_rate D_U_L11_00162018
#define ship_alt_pitch_rate D_U_L11_0016201C
#define ship_alt_yaw_rate D_U_L11_00162020
#define ship_camera_back_offset D_U_L11_00162024
#define ship_camera_up_offset D_U_L11_00162028
#define ship_second_camera_back_offset D_U_L11_0016202C
#define ship_second_camera_up_offset D_U_L11_00162030
#elif defined(VERSION_PAL_V1)
#define ship_boost_speed D_E1_L11_00161F78
#define ship_boost_accel D_E1_L11_00161F7C
#define ship_slowdown_rate D_E1_L11_00161F80
#define ship_steer_start_frames D_E1_L11_00161F84
#define ship_bounce_yaw_scale D_E1_L11_00161F88
#define ship_bounce_pitch_scale D_E1_L11_00161F8C
#define ship_pitch_rate D_E1_L11_00161F94
#define ship_yaw_rate D_E1_L11_00161F98
#define ship_alt_pitch_rate D_E1_L11_00161F9C
#define ship_alt_yaw_rate D_E1_L11_00161FA0
#define ship_camera_back_offset D_E1_L11_00161FA4
#define ship_camera_up_offset D_E1_L11_00161FA8
#define ship_second_camera_back_offset D_E1_L11_00161FAC
#define ship_second_camera_up_offset D_E1_L11_00161FB0
#endif

/* How the jet flies: speeds per frame, all times ship_speed_scale (1), and turns per frame */
extern float ship_launch_accel SDATA(ship_launch_accel);
extern int ship_launch_frames SDATA(ship_launch_frames);
extern int ship_steer_start_frames SDATA(ship_steer_start_frames);
extern float ship_cruise_accel SDATA(ship_cruise_accel);
extern float ship_cruise_speed SDATA(ship_cruise_speed);
extern float ship_boost_speed SDATA(ship_boost_speed);
extern float ship_boost_accel SDATA(ship_boost_accel);
extern float ship_slowdown_rate SDATA(ship_slowdown_rate);
extern float ship_pitch_rate SDATA(ship_pitch_rate);
extern float ship_yaw_rate SDATA(ship_yaw_rate);
extern float ship_alt_pitch_rate SDATA(ship_alt_pitch_rate); /* with L3 held */
extern float ship_alt_yaw_rate SDATA(ship_alt_yaw_rate);
extern float ship_bank_angle SDATA(ship_bank_angle);
extern float ship_model_roll_tilt SDATA(ship_model_roll_tilt);
extern float ship_model_pitch_tilt SDATA(ship_model_pitch_tilt);
extern float ship_model_yaw_tilt SDATA(ship_model_yaw_tilt);
/* The springs that make the stick, the roll and the camera smooth */
extern float ship_stick_x_spring_stiffness SDATA(ship_stick_x_spring_stiffness);
extern float ship_stick_x_spring_damping SDATA(ship_stick_x_spring_damping);
extern float ship_stick_x_spring_max_speed SDATA(ship_stick_x_spring_max_speed);
extern float ship_stick_x_spring_max_speed_alt SDATA(ship_stick_x_spring_max_speed_alt);
extern float ship_stick_y_spring_stiffness SDATA(ship_stick_y_spring_stiffness);
extern float ship_stick_y_spring_damping SDATA(ship_stick_y_spring_damping);
extern float ship_stick_y_spring_max_speed SDATA(ship_stick_y_spring_max_speed);
extern float ship_stick_y_spring_max_speed_alt SDATA(ship_stick_y_spring_max_speed_alt);
extern float ship_bank_spring_stiffness SDATA(ship_bank_spring_stiffness);
extern float ship_bank_spring_damping SDATA(ship_bank_spring_damping);
extern float ship_bank_spring_max_speed SDATA(ship_bank_spring_max_speed);
extern float ship_camera_roll_spring_stiffness SDATA(ship_camera_roll_spring_stiffness);
extern float ship_camera_roll_spring_damping SDATA(ship_camera_roll_spring_damping);
extern float ship_camera_roll_spring_max_speed SDATA(ship_camera_roll_spring_max_speed);
extern float ship_camera_pitch_spring_stiffness SDATA(ship_camera_pitch_spring_stiffness);
extern float ship_camera_pitch_spring_damping SDATA(ship_camera_pitch_spring_damping);
extern float ship_camera_pitch_spring_max_speed SDATA(ship_camera_pitch_spring_max_speed);
extern float ship_camera_yaw_spring_stiffness SDATA(ship_camera_yaw_spring_stiffness);
extern float ship_camera_yaw_spring_damping SDATA(ship_camera_yaw_spring_damping);
extern float ship_camera_yaw_spring_max_speed SDATA(ship_camera_yaw_spring_max_speed);
extern float ship_camera_x_spring_stiffness SDATA(ship_camera_x_spring_stiffness);
extern float ship_camera_x_spring_damping SDATA(ship_camera_x_spring_damping);
extern float ship_camera_x_spring_max_speed SDATA(ship_camera_x_spring_max_speed);
extern float ship_camera_y_spring_stiffness SDATA(ship_camera_y_spring_stiffness);
extern float ship_camera_y_spring_damping SDATA(ship_camera_y_spring_damping);
extern float ship_camera_y_spring_max_speed SDATA(ship_camera_y_spring_max_speed);
extern float ship_camera_z_spring_stiffness SDATA(ship_camera_z_spring_stiffness);
extern float ship_camera_z_spring_damping SDATA(ship_camera_z_spring_damping);
extern float ship_camera_z_spring_max_speed SDATA(ship_camera_z_spring_max_speed);
/* Where the camera is behind the jet, and how the stick and the boost move it */
extern float ship_camera_back_offset SDATA(ship_camera_back_offset);
extern float ship_camera_up_offset SDATA(ship_camera_up_offset);
extern float ship_camera_offset_scale SDATA(ship_camera_offset_scale);
#ifdef JET_HAS_TWO_VIEWS
extern float ship_second_camera_back_offset SDATA(ship_second_camera_back_offset);
extern float ship_second_camera_up_offset SDATA(ship_second_camera_up_offset);
#endif
extern float ship_camera_side_shift SDATA(ship_camera_side_shift);
extern float ship_camera_pitch_back_shift SDATA(ship_camera_pitch_back_shift);
extern float ship_camera_pitch_up_shift SDATA(ship_camera_pitch_up_shift);
extern float ship_camera_speed_back_shift SDATA(ship_camera_speed_back_shift);
extern float ship_camera_roll_stick SDATA(ship_camera_roll_stick);
extern float ship_camera_roll_follow SDATA(ship_camera_roll_follow);
extern float ship_camera_pitch_offset SDATA(ship_camera_pitch_offset);
extern float ship_fov SDATA(ship_fov);
extern float ship_boost_fov SDATA(ship_boost_fov);
/* What it does when it flies into something */
extern float ship_bounce_yaw_scale SDATA(ship_bounce_yaw_scale);
extern float ship_bounce_pitch_scale SDATA(ship_bounce_pitch_scale);
extern float ship_bump_speed_scale SDATA(ship_bump_speed_scale);
extern float ship_bump_damage SDATA(ship_bump_damage);
extern int ship_bump_cooldown SDATA(ship_bump_cooldown);

extern void adjust_ship_steering_for_flight_bounds(Moby *moby, float *x, float *y);

#define UNKNOWN_CLASS 402 /* no level has this class */

/* One frame of the flight. After ship_launch_frames of taking off, Cross gives the boost and without it the jet has its
   normal speed: it can not stop. The left stick turns it, faster with L3 held; up and down go to 80 degrees. The camera
   hangs behind on springs and moves with the stick and the boost. Whoever flies into the level crashes; flying into a
   moby bounces the jet off, slows it down and costs health, but the crates with missiles and the parachutes do not. (A
   crate with health does when it is still solid.) */
void update_player_ship_flight(void *jet, void *data) {
    Moby *moby = jet;
    JetFighterVars *vars = data;
    Vec4 start;
    Vec4 back;
    Vec4 up;
    Vec4 step;
    Vec4 way;
    Vec4 camera_rot;
    Vec4 camera_offset;
    Vec4 offset;
#ifdef JET_HAS_TWO_VIEWS
    Vec4 want[2];
    Vec4 goal[2];
#define WANT want[vars->view]
#define GOAL goal[0]
#define CAMERA_ANGLES goal[1].f /* the place of the second view, used again */
#else
    Vec4 want;
    Vec4 goal;
#define WANT want
#define GOAL goal
#define CAMERA_ANGLES rot
#endif
    Matrix3 basis;
#ifndef JET_HAS_TWO_VIEWS
    float rot[3];
#endif
    float stick[2];
    float boost;
    float view_angle, yaw;
    int boost_button = PAD_CROSS;

    up.q = 0;
    up.f[2] = g_frame_time * 8.0f * ship_speed_scale;
    back.q = up.q;
    up.q = 0;
    up.f[2] = 1.0f;
    moby->flags &= ~MOBY_OWN_MATRIX;
#ifdef JET_HAS_TWO_VIEWS
    if (((PadState *)g_controller_state)->raw_pressed & PAD_LEFT) {
        vars->view += 1;
        if (vars->view >= 2)
            vars->view = 0;
    }
#endif
    if (ship_launch_frames < vars->launch_frames) {
        if (((PadState *)g_controller_state)->raw_held & boost_button) {
            int per;
            MoveUsage *usage = usage_stats;
            if (usage[USAGE_JET_BOOST].count <= 65534)
                usage[USAGE_JET_BOOST].count++;
            per = 600;
            if (scale_ticks(gameplay_event_frame_count) / per > usage[USAGE_JET_BOOST].last_time)
                usage[USAGE_JET_BOOST].last_time = scale_ticks(gameplay_event_frame_count) / USAGE_TIME_UNIT;
            usage[USAGE_JET_BOOST].level_mask =
                usage[USAGE_JET_BOOST].level_mask | (1 << g_current_level_index) | USAGE_ANYWHERE;
            {
                float accel = ship_boost_accel * ship_speed_scale;
                float top = ship_boost_speed * ship_speed_scale;
                float speed = vars->speed + accel;
                vars->speed = speed;
                if (top < speed)
                    vars->speed = top;
            }
        } else {
            float top = ship_cruise_speed * ship_speed_scale;
            float accel = ship_cruise_accel * ship_speed_scale;
            float speed = vars->speed;
            if (speed < top - accel) {
                vars->speed = speed + accel;
            } else if (top < speed) {
                vars->speed = speed + (top - speed) * ship_slowdown_rate;
            } else {
                vars->speed = top;
            }
        }
    } else {
        vars->launch_frames++;
        vars->speed = vars->speed + ship_launch_accel * ship_speed_scale;
    }
    if (ship_steer_start_frames < vars->launch_frames) {
        float x_max_speed, y_max_speed;
        int held = ((PadState *)g_controller_state)->held;
        float x = HERO->stick_x;
        float y = HERO->stick_y;
        x_max_speed = ship_stick_x_spring_max_speed;
        y_max_speed = ship_stick_y_spring_max_speed;
        stick[0] = x;
        stick[1] = y;
        if (held & PAD_L3) {
            stick[0] = x / ship_yaw_rate * ship_alt_yaw_rate;
            stick[1] = y / ship_pitch_rate * ship_alt_pitch_rate;
            x_max_speed = ship_stick_x_spring_max_speed_alt;
            y_max_speed = ship_stick_y_spring_max_speed_alt;
        }
        adjust_ship_steering_for_flight_bounds(moby, &stick[0], &stick[1]);
        Spring(&vars->stick_x, stick[0], &vars->stick_velocity[0], ship_stick_x_spring_stiffness,
               ship_stick_x_spring_damping, x_max_speed);
        Spring(&vars->stick_y, stick[1], &vars->stick_velocity[1], ship_stick_y_spring_stiffness,
               ship_stick_y_spring_damping, y_max_speed);
        spring_angle(&vars->flight_rot.x, vars->stick_x * ship_bank_angle, &vars->roll_velocity, 0,
                     ship_bank_spring_stiffness, ship_bank_spring_damping, ship_bank_spring_max_speed);
        {
            float pitch = FastSubRots(vars->flight_rot.y, vars->stick_y * ship_pitch_rate);
            vars->flight_rot.y = pitch;
            if (DEG(80) < pitch) {
                vars->flight_rot.y = DEG(80);
            } else if (pitch < -DEG(80)) {
                vars->flight_rot.y = -DEG(80);
            }
        }
        vars->flight_rot.z = FastSubRots(vars->flight_rot.z, vars->stick_x * ship_yaw_rate);
    }
    BuildSphericalOffset(step.f, vars->speed, vars->flight_rot.z, -vars->flight_rot.y);
    vec_scale_to_length(&vars->heading, step.f, 1.0f);
    qcopy(start.f, &moby->pos);
    FastVecAdd(&moby->pos, &moby->pos, step.f);
    {
        float range = ship_boost_speed - ship_cruise_speed;
        float above = vars->speed - ship_cruise_speed;
        if (above < 0.0f) {
            boost = 0.0f / range;
        } else {
            boost = above / range;
        }
    }
    GOAL.q = 0;
#ifdef JET_HAS_TWO_VIEWS
    goal[1].q = 0;
#endif
    vars->boost = boost;
    GOAL.f[0] = ((ship_camera_back_offset - vars->stick_y * ship_camera_pitch_back_shift) -
                 boost * ship_camera_speed_back_shift) *
                ship_camera_offset_scale;
    GOAL.f[1] = vars->stick_x * ship_camera_side_shift * ship_camera_offset_scale;
    GOAL.f[2] = (ship_camera_up_offset + vars->stick_y * ship_camera_pitch_up_shift) * ship_camera_offset_scale;
#ifdef JET_HAS_TWO_VIEWS
    goal[1].f[0] = ship_second_camera_back_offset * ship_camera_offset_scale;
    goal[1].f[2] = ship_second_camera_up_offset * ship_camera_offset_scale;
    want[0] = goal[0];
    want[1] = goal[1];
#else
    want = goal;
#endif
    Spring(&vars->camera_offset[0], WANT.f[0], &vars->camera_offset_velocity[0], ship_camera_x_spring_stiffness,
           ship_camera_x_spring_damping, ship_camera_x_spring_max_speed);
    Spring(&vars->camera_offset[1], WANT.f[1], &vars->camera_offset_velocity[1], ship_camera_y_spring_stiffness,
           ship_camera_y_spring_damping, ship_camera_y_spring_max_speed);
    Spring(&vars->camera_offset[2], WANT.f[2], &vars->camera_offset_velocity[2], ship_camera_z_spring_stiffness,
           ship_camera_z_spring_damping, ship_camera_z_spring_max_speed);
    offset.f[0] = vars->camera_offset[0];
    offset.f[1] = vars->camera_offset[1];
    offset.f[2] = vars->camera_offset[2];
    offset.f[3] = 0.0f;
    euler_rotation_basis(&basis, &vars->flight_rot);
    transform_vector_by_basis(camera_offset.f, offset.f, &basis);
    FastVecAdd(GOAL.f, &moby->pos, camera_offset.f);
    set_camera_position(GOAL.f);
    CAMERA_ANGLES[0] =
        FastAddRots(vars->flight_rot.x * ship_camera_roll_follow, vars->stick_x * ship_camera_roll_stick);
    CAMERA_ANGLES[1] =
        FastSubRots(FastAddRots(vars->flight_rot.y, ship_camera_pitch_offset), vars->stick_y * ship_pitch_rate);
    CAMERA_ANGLES[2] = vars->flight_rot.z;
    spring_angle(&vars->camera_rot.x, CAMERA_ANGLES[0], &vars->camera_rot_velocity[0], 0,
                 ship_camera_roll_spring_stiffness, ship_camera_roll_spring_damping, ship_camera_roll_spring_max_speed);
    spring_angle(&vars->camera_rot.y, CAMERA_ANGLES[1], &vars->camera_rot_velocity[1], 0,
                 ship_camera_pitch_spring_stiffness, ship_camera_pitch_spring_damping,
                 ship_camera_pitch_spring_max_speed);
    spring_angle(&vars->camera_rot.z, CAMERA_ANGLES[2], &vars->camera_rot_velocity[2], 0,
                 ship_camera_yaw_spring_stiffness, ship_camera_yaw_spring_damping, ship_camera_yaw_spring_max_speed);
    camera_rot.f[0] = vars->camera_rot.x;
    camera_rot.f[2] = FastSubRots(vars->camera_rot.z, vars->look_yaw);
    camera_rot.f[1] = FastSubRots(vars->camera_rot.y, vars->look_pitch);
    set_camera_rotation(camera_rot.f);
    view_angle = (((PadState *)g_controller_state)->raw_held & boost_button) ? ship_boost_fov : ship_fov;
    ApproachWithVelocity(&vars->view_angle, view_angle, &vars->view_angle_velocity, g_frame_time_sq + g_frame_time_sq,
                         g_frame_time_sq + g_frame_time_sq, g_frame_time + g_frame_time);
    {
        float half = vars->view_angle * 0.5f;
        float tangent = FastSin(half) / FastCos(half);
        pokitaru_view_tan_half_fov[0] = tangent;
    }
    UpdateViewContext();
    moby->rot.x = FastAddRots(vars->flight_rot.x, vars->stick_x * ship_model_roll_tilt);
    moby->rot.y = FastAddRots(vars->flight_rot.y, -vars->stick_y * ship_model_pitch_tilt);
    moby->rot.z = FastAddRots(vars->flight_rot.z, -vars->stick_x * ship_model_yaw_tilt);
    if (coll_sphere(&moby->pos, 2.0f, 0, moby)) {
        if (JET_HIT_MOBY == 0) {
            spawn_explosion(moby, pokitaru_zero_vec, 0, 8.0f, 100.0f, 30, 10, 24, 16.0f, 8.0f, 9.0f, 1.0f, -1, 50.0f, 1,
                            1, -1, 0);
            moby->visible = 0;
            moby->state = JET_CRASHED;
            moby->flags |= MOBY_HIDDEN;
            vars->timer = scale_ticks(90);
        } else {
            short oclass = JET_HIT_MOBY->oclass;
            if (oclass != MOBY_CLASS_RATCHET && oclass != UNKNOWN_CLASS && oclass != MOBY_CLASS_SHIP_CRATE_MISSILES &&
                oclass != MOBY_CLASS_SHIP_CRATE_PARACHUTE) {
                float turn;
                qcopy(&moby->pos, &JET_HIT.pushed);
                reflect_vector(step.f, step.f, &JET_HIT.normal);
                turn = FastSubRots(fast_atan2(step.f[0], step.f[1]), vars->flight_rot.z);
                vars->flight_rot.z = FastAddRots(vars->flight_rot.z, turn * ship_bounce_yaw_scale);
                turn = FastSubRots(-fast_atan2(vector_length_xy(step.f), step.f[2]), vars->flight_rot.y);
                vars->flight_rot.y = FastAddRots(vars->flight_rot.y, turn * ship_bounce_pitch_scale);
                vars->speed = vars->speed * ship_bump_speed_scale;
                if (vars->bump_cooldown == 0) {
                    HERO->ship_hp = HERO->ship_hp - ship_bump_damage;
                    if (HERO->ship_hp < 0.0f) {
                        FastVecSub(way.f, &JET_HIT.corner_0, &JET_HIT.corner_1);
                        vec_scale_to_length(way.f, way.f, 1.0f);
                        reflect_vector(back.f, step.f, &JET_HIT.normal);
                        vec_scale_to_length(back.f, back.f, g_frame_time + g_frame_time);
                        vec_scale_to_length(up.f, &JET_HIT.normal, 1.0f);
                        spawn_explosion(moby, back.f, 0, 8.0f, 100.0f, 30, 10, 24, 16.0f, 8.0f, 9.0f, 1.0f, -1, 50.0f,
                                        1, 1, -1, 0);
                        moby->state = JET_CRASHED;
                    }
                    vars->bump_cooldown = ship_bump_cooldown;
                }
            }
        }
    }
    if (((MoveUsage *)VIA_BASE(help_records))[HELP_RECORD_JET_CONTROLS].count == 0) {
        help_request(HELP_JET_CONTROLS, HELP_RECORD_JET_CONTROLS);
    }
    AddDrawCallback(draw_ship_hud, moby);
    try_fire_ship_projectile(moby, vars);
    yaw = FastAddRots(vars->camera_rot.z, -vars->stick_x / 7.0f);
    update_ship_shot_firing_and_reticle(moby, vars, yaw,
                                        -FastAddRots(vars->camera_rot.y, -(vars->stick_y / 7.0f) - 0.1f));
}

extern unsigned char item_available[];
extern char voice_pool[];
extern char hero_pos[];
/* The cuboids of the level. */
extern LevelCuboid *pokitaru_cuboids MACRO_ADDR;

/* KEPT: declared as an array, for the same code */
extern char *pokitaru_effect_texture_data_base MACRO_ADDR;
extern float pokitaru_fade_level MACRO_ADDR; /* how dark the screen is, 0 to 1 */
extern int pokitaru_occl_fallback_mode MACRO_ADDR; /* enum OcclFallback: occl_fallback_mode of the level */
extern char jet_fighter_missing_park_point_format[];
extern char jet_fighter_missing_hero_point_format[];
extern float ship_hit_deflect_scale SDATA(ship_hit_deflect_scale);
/* KEPT: floats, declared as shorts for the same code */
#define ASM_NAME(name) ASM_NAME_OF(name)
#define ASM_NAME_OF(name) __asm__(#name)
extern short ship_bounce_yaw_scale_s ASM_NAME(ship_bounce_yaw_scale);
extern short ship_bounce_pitch_scale_s ASM_NAME(ship_bounce_pitch_scale);
extern float ship_max_hp SDATA(ship_max_hp);
extern int ship_hud_clut_saved SDATA(ship_hud_clut_saved);
extern float ship_board_radius SDATA(ship_board_radius); /* 0: they must touch */
extern unsigned char ship_max_missiles;
extern unsigned char ship_start_missiles;
extern float ship_start_hp SDATA(ship_start_hp);
extern float ship_start_speed SDATA(ship_start_speed);
extern int ship_mission_end_ticks SDATA(ship_mission_end_ticks);
extern EffectTexture pokitaru_effect_textures[];

extern short count_hunting_blarg_ships(int);

#define TEX_HP_BAR 60 /* row of pokitaru_effect_textures */
#define FADE_SPEED 4.0f /* per second */
#define JET_HIT_MASK (HIT_FROM_MOBY | HIT_BREAKS_METAL | HIT_HURTS_HERO) /* the hits that hurt the jet */
/* Stops one of the jet's sounds, if it still plays */
#define STOP_VOICE(slot)                                          \
    if ((slot) != -1) {                                           \
        VoicePoolRow *voice = VOICE_ROW(slot);                    \
        if (voice->owner == moby && voice->state != VOICE_FREE) { \
            Sound_StopSlot(slot);                                 \
        }                                                         \
    }                                                             \
    (slot) = -1;

/* Blarg ships after the hero: at most 4 less one for each tanker but the first */
#define HUNTERS_AND_TANKERS 5
#define FIRST_HUNTER_TICKS 1800
#define NEXT_HUNTER_TICKS 240

/* The jet. It waits until the hero (as Ratchet) touches it and presses Triangle; they need the Pilot's Helmet. The
   picture fades out and in again 30 metres higher, and the flight starts (update_player_ship_flight). A Blarg ship
   comes after the hero after 30 seconds and then every 4 (this time only counts while a tanker is in the picture and
   there is room for another), more of them the fewer tankers are left. With all tankers gone the mission is done: it
   flies on for a moment, and then the hero is back near the beach and the jet is hidden. Hits that do not destroy it
   push it off its way. When the player leaves the flight from the menu, the jet is where it started and the hero near
   the beach. */
void jet_fighter_update(Moby *moby) {
    JetFighterVars *vars;
    HitMessage *hit;
    float way[4];
    int state;
    int last_state;

    if (moby != 0) {
        vars = *(JetFighterVars **)&moby->pvars;
        fast_dec_timer(&vars->bump_cooldown);
        state = moby->state;
        /* Hits: they take health and push it off its way. The last one ends the flight. */
        if (state != JET_CRASHED && state != JET_WAITS && state != JET_BOARDS) {
            hit = (HitMessage *)MobyGetHitMessage(moby, JET_HIT_MASK, 0);
            if (hit != 0 && moby->state == JET_FLIES) {
                Hero *pilot = HERO;
                if (hit->damage < pilot->ship_hp) {
                    pilot->ship_hp = pilot->ship_hp - hit->damage;
                    if (hit->has_push & 1) {
                        Vec4 *push;
                        float strength;
                        push = &hit->push;
                        strength = hit->damage * ship_hit_deflect_scale;
                        BuildSphericalOffset(way, vars->speed, vars->flight_rot.z, -vars->flight_rot.y);
                        FastVecAdd(&moby->pos, &moby->pos, push);
                        reflect_vector(way, way, push);
                        vars->flight_rot.z = FastAddRots(vars->flight_rot.z,
                                                         FastSubRots(fast_atan2(way[0], way[1]), vars->flight_rot.z) *
                                                             *(float *)&ship_bounce_yaw_scale_s * strength);
                        vars->flight_rot.y =
                            FastAddRots(vars->flight_rot.y,
                                        FastSubRots(fast_atan2(vector_length_xy(way), way[2]), vars->flight_rot.y) *
                                            *(float *)&ship_bounce_pitch_scale_s * strength);
                    }
                } else {
                    /* BUG (assumed): the time until the level starts again is in vars->timer, which is still 1 here, so
                       it starts at once. A jet that flies into something in the end has the same. */
                    BuildSphericalOffset(way, vars->speed, vars->flight_rot.z, -vars->flight_rot.y);
                    pilot->ship_hp = 0.0f;
                    moby->state = JET_CRASHED;
                    vars->unk_062 = 180;
                    pilot->motion.pos.f[2] = pilot->motion.pos.f[2] + 0.2f;
                    pilot->moby->collision_disable = 0;
                    l11_HeroEnterMoveState(HERO_STATE_IDLE, 1);
                    pilot->ship_moby = 0;
                    pilot->ship_oclass = -1;
                    spawn_explosion(moby, way, 0, 0.0f, 0.0f, 10, 3, 16, 4.0f, 2.0f, 9.0f, 1.0f, -1, 15.0f, 1, 1, -1,
                                    0);
                }
            }
        }
        moby->hit_slot = MOBY_NO_HIT;
        {
            Hero *pilot = HERO;
            if (pilot->ship_moby == moby) {
                pilot->ship_flags &= ~SHIP_IS_STEERED;
                pilot->ship_hp_percent = (int)(pilot->ship_hp / ship_max_hp * 200.0f);
            }
        }
        switch (moby->state) {
            /* Once: its values and the place where it stands. With the mission done it is hidden. */
            case JET_STARTS:
                moby->state = JET_WAITS;
                vars->view = 0;
                moby->scale = moby->pclass->scale;
                vars->camera_rot.x = vars->flight_rot.x;
                vars->camera_rot.y = vars->flight_rot.y;
                {
                    float angle = fast_atan2(1.0f, pokitaru_view_tan_half_fov[0]);
                    angle = angle + angle;
                    vars->view_angle_velocity = 0.0f;
                    vars->level_view_angle = angle;
                    vars->view_angle = angle;
                }
                qcopy(&vars->flight_rot, &moby->rot);
                qcopy(&vars->stand_rot, &moby->rot);
                qcopy(&vars->stand_pos, &moby->pos);
                *(char **)&ship_hud_clut =
                    pokitaru_effect_texture_data_base + (pokitaru_effect_textures + TEX_HP_BAR)->palette * 16;
                if (ship_hud_clut_saved == 0) {
                    *(Palette *)ship_hud_clut_backup = **(Palette **)&ship_hud_clut;
                }
                ship_hud_clut_saved = 1;
                vars->timer = 1;
                vars->targets_left = 1;
                vars->fade = 0.0f;
                if (moby->mission != MISSION_NONE &&
                    saved_mission_state[g_current_level_index][moby->mission] == MISSION_DONE) {
                    moby->state = JET_IS_PARKED;
                    moby->collision = 0;
                    moby->flags |= MOBY_HIDDEN;
                    moby->visible = 0;
                }
                break;
            /* The hero gets in with Triangle when they are near and have the Pilot's Helmet; without it there is a
               hint. */
            case JET_WAITS: {
                Hero *pilot = HERO;
                if (moby_bounds_distance(moby, pilot->moby) < ship_board_radius
#ifndef JET_HAS_TWO_VIEWS
                    /* The first two versions do not look at what the hero does or who they are. */
                    && pilot->state.current != HERO_STATE_RIDE && pilot->state.current != HERO_STATE_VISIBOMB &&
                    pilot->vehicle_mode == HERO_AS_RATCHET
#endif
                ) {
                    if (item_available[ITEM_PILOTS_HELMET] != 0) {
                        try_set_help_message(7, TEXT_ASK_FLY_JET);
                    } else {
                        /* the hint about the helmet: again only after 8 to 18 seconds at 60 Hz away (last_time counts
                           in tens) */
                        int elapsed, period;
                        MoveUsage *records;
                        elapsed = scale_ticks(gameplay_event_frame_count);
                        period = 600;
                        records = help_records;
                        elapsed -= records[HELP_RECORD_NEED_PILOTS_HELMET].last_time * period;
                        if (elapsed > (int)((float)scale_ticks(18) * 60.0f) ||
                            records[HELP_RECORD_NEED_PILOTS_HELMET].last_time * period == 0) {
                            help_request(HELP_NEED_PILOTS_HELMET, HELP_RECORD_NEED_PILOTS_HELMET);
                        } else if (scale_ticks(gameplay_event_frame_count) / USAGE_TIME_UNIT >
                                   records[HELP_RECORD_NEED_PILOTS_HELMET].last_time) {
                            records[HELP_RECORD_NEED_PILOTS_HELMET].last_time =
                                scale_ticks(gameplay_event_frame_count) / USAGE_TIME_UNIT;
                        }
                    }
                    if (item_available[ITEM_PILOTS_HELMET] != 0 && (pad0_pressed & PAD_TRIANGLE)) {
                        moby->state = JET_BOARDS;
#ifndef JET_HAS_TWO_VIEWS
                        l11_HeroEnterMoveState(HERO_STATE_RIDE, 1);
#endif
                        vars->unk_118 = -1;
                    }
                } else {
                    vars->unk_118 = -1;
                    if (vars->fade != 0.0f) {
                        ApproachValue(&vars->fade, 0.0f, g_frame_time * FADE_SPEED);
                        pokitaru_fade_level = vars->fade;
                    }
                }
                break;
            }
            /* The picture gets dark. Then the jet is 30 higher and the values of the flight are set. */
            case JET_BOARDS: {
                float fade;
                ApproachValue(&vars->fade, 1.0f, g_frame_time * FADE_SPEED);
                fade = vars->fade;
                pokitaru_fade_level = fade;
                if (fade == 1.0f) {
#ifdef JET_HAS_TWO_VIEWS
                    l11_HeroEnterMoveState(HERO_STATE_RIDE, 1);
#endif
                    moby->pos.z = moby->pos.z + 30.0f;
                    request_music_track(2, 6);
                    clear_vector(&vars->flight_rot);
                    clear_vector(&vars->camera_rot);
                    vars->camera_rot.z = moby->rot.z;
                    vars->flight_rot.z = vars->camera_rot.z;
                    vars->hunter_timer = scale_ticks(FIRST_HUNTER_TICKS);
                    if (((MoveUsage *)VIA_BASE(help_records))[HELP_RECORD_JET_CONTROLS].count == 0) {
                        help_request(HELP_JET_CONTROLS, HELP_RECORD_JET_CONTROLS);
                    }
                    moby->state = JET_FLIES;
                    {
                        Hero *pilot = HERO;
                        pilot->ship_moby = moby;
                        pilot->ship_oclass = *(unsigned short *)&moby->oclass;
                        pilot->ship_ammo = ship_start_missiles;
                        pilot->unk_160E = 1;
                        pilot->ship_ammo_max = ship_max_missiles;
                        pilot->unk_15F8 = ship_max_missiles;
                        pilot->ship_hp = ship_start_hp;
                        vars->shown_hp = 0.0f;
                        vars->shown_bar = 255;
                        pilot->ship_hp_max = ship_max_hp;
                        pilot->unk_1604 = 100.0f;
                        pilot->unk_15F9 = 3;
                        pilot->unk_15FA = 3;
                        pilot->unk_15FB = 3;
                        pilot->ship_flags = 0;
                        pose_camera_start(pokitaru_camera_pos, pokitaru_camera_pos + 4, 1, 0, 0);
                        vars->speed = ship_start_speed;
                        vars->launch_frames = 0;
                        vars->stick_x = 0.0f;
                        vars->stick_y = 0.0f;
                        vars->rocket_cooldown = 0;
                        vars->shot_cooldown = 0;
                        vars->look_yaw = 0.0f;
                        vars->look_pitch = 0.0f;
                        moby->draw_dist = 255;
                        moby->update_dist = 255;
                        vars->camera_offset[0] = ship_camera_back_offset * ship_camera_offset_scale;
                        vars->camera_offset[2] = ship_camera_up_offset * ship_camera_offset_scale;
                        vars->camera_offset[1] = 0.0f;
                        pilot->moby->collision_disable = -1;
                        moby->scale = moby->pclass->scale * ship_camera_offset_scale;
                        pilot->hide_hero = 1;
                    }
                }
                break;
            }
            /* Flies until no tanker is left, or the hero gets out through the menu. Now and then another ship comes
               after them. */
            case JET_FLIES: {
                int hunters;
                if (vars->fade != 0.0f) {
                    ApproachValue(&vars->fade, 0.0f, g_frame_time * FADE_SPEED);
                    pokitaru_fade_level = vars->fade;
                }
                pokitaru_occl_fallback_mode = OCCL_FALLBACK_OCTANT;
                update_player_ship_flight(moby, vars);
                hunters = (int)count_hunting_blarg_ships(vars->hunter_group);
                if (vars->targets_visible != 0 && hunters < HUNTERS_AND_TANKERS - vars->targets_left &&
                    fast_dec_timer(&vars->hunter_timer) != 0 && activate_listed_blarg_ship(vars->hunter_group) != 0) {
                    vars->hunter_timer = scale_ticks(NEXT_HUNTER_TICKS);
                }
                if (vars->targets_left <= 0) {
                    vars->timer = ship_mission_end_ticks;
                    moby->state = JET_WINS;
                }
                {
                    Hero *pilot = HERO;
                    if (pilot->ship_flags & SHIP_IS_LEFT) {
                        moby->state = JET_LEFT;
                    }
                }
                break;
            }
            /* Back to where it stood, and the hero beside the beach. */
            case JET_LEFT: {
                Hero *pilot = HERO;
                LevelCuboid *place;
                pilot->hide_hero = 0;
                pilot->moby->collision_disable = 0;
                l11_HeroEnterMoveState(HERO_STATE_IDLE, 1);
                pose_camera_end(0);
                set_hud_element_flags(pilot->ship_hud_element, 0);
                request_music_track(0, 8);
                qcopy(&moby->pos, &vars->stand_pos);
                qcopy(&moby->rot, &vars->stand_rot);
                moby->scale = moby->pclass->scale;
                refresh_moby_spatial_bounds_from_basis(moby);
                place = &pokitaru_cuboids[vars->hero_cuboid];
                place_hero(&place->pos, &place->rot, HERO_STATE_IDLE, 1);
                STOP_VOICE(vars->engine_voice)
                STOP_VOICE(vars->other_voice)
                moby->state = JET_WAITS;
                vars->fade = 0.99f;
                pokitaru_fade_level = 0.99f;
                break;
            }
            /* It counts as a death when the time is over. */
            case JET_CRASHED:
                pokitaru_occl_fallback_mode = OCCL_FALLBACK_OCTANT;
                if (fast_dec_timer(&vars->timer) != 0) {
                    count_hero_death();
                }
                break;
            /* Flies on for a while, then the picture gets dark. The hero is on the ground again and the mission is
               done. */
            case JET_WINS:
                pokitaru_occl_fallback_mode = OCCL_FALLBACK_OCTANT;
                update_player_ship_flight(moby, vars);
                if (fast_dec_timer(&vars->timer) != 0) {
                    float fade;
                    ApproachValue(&vars->fade, 1.0f, g_frame_time * FADE_SPEED);
                    fade = vars->fade;
                    pokitaru_fade_level = fade;
                    if (fade >= 1.0f) {
                        Hero *pilot = HERO;
                        int cuboid;
                        pilot->hide_hero = 0;
                        pilot->moby->collision_disable = 0;
                        l11_HeroEnterMoveState(HERO_STATE_IDLE, 1);
                        pose_camera_end(0);
                        request_music_track(0, 8);
                        moby->visible = 0;
                        moby->flags |= MOBY_HIDDEN;
                        moby->collision = 0;
                        cuboid = vars->park_cuboid;
                        if (cuboid == -1) {
                            STUB_printf(jet_fighter_missing_park_point_format);
                            qcopy(&moby->pos, &vars->stand_pos);
                            qcopy(&moby->rot, &vars->stand_rot);
                        } else {
                            LevelCuboid *cuboids = pokitaru_cuboids;
                            qcopy(&moby->pos, &cuboids[cuboid].pos);
                            qcopy(&moby->rot, &cuboids[cuboid].rot);
                        }
                        refresh_moby_spatial_bounds_from_basis(moby);
                        if (vars->hero_cuboid == -1) {
                            STUB_printf(jet_fighter_missing_hero_point_format);
                        } else {
                            LevelCuboid *place;
                            place = &pokitaru_cuboids[vars->hero_cuboid];
                            place_hero(&place->pos, &place->rot, HERO_STATE_IDLE, 1);
                        }
                        if (moby->mission != MISSION_NONE) {
                            mission_set_done(moby->mission);
                        }
                        moby->state = JET_IS_PARKED;
                    }
                }
                break;
            /* The picture gets light again. */
            case JET_IS_PARKED:
                if (vars->fade != 0.0f) {
                    ApproachValue(&vars->fade, 0.0f, g_frame_time * FADE_SPEED);
                    pokitaru_fade_level = vars->fade;
                }
                break;
            case JET_STATE_3:
            case JET_STATE_6:
            case JET_STATE_10:
                break;
        }
        /* It stays inside the level. */
        if (moby->pos.x < 15.0f)
            moby->pos.x = 15.0f;
        if (moby->pos.x > 1008.0f)
            moby->pos.x = 1008.0f;
        if (moby->pos.y < 15.0f)
            moby->pos.y = 15.0f;
        if (moby->pos.y > 1008.0f)
            moby->pos.y = 1008.0f;
        if (moby->pos.z < 15.0f)
            moby->pos.z = 15.0f;
        if (moby->pos.z > 1008.0f)
            moby->pos.z = 1008.0f;
        last_state = moby->state;
        if (last_state == JET_FLIES) {
            /* the hero is where the jet is */
            qcopy(hero_pos, &moby->pos);
            qcopy(hero_pos + 16, &vars->flight_rot);
        }
        if (last_state >= JET_STATE_3 && last_state <= JET_FLIES) {
            emit_jet_flames(moby, vars);
            if (voice_is_playing(moby, vars->engine_voice) == 0) {
                vars->engine_voice = Moby_PlaySound(0, 4, moby);
            }
        } else {
            STOP_VOICE(vars->engine_voice)
        }
    }
}

#define EDGE_WIDTH 10.0f
#define LOWEST_FLIGHT 260.0f
#define STEEPEST_AT_EDGE DEG(30)

/* The fence round the space the jet may fly in: within 10 metres of its side or top, or lower than LOWEST_FLIGHT, the
   stick is taken over, all of it at the edge or 10 metres below LOWEST_FLIGHT, so that the jet turns back. It looks at
   where the jet will be in a second. `x` and `y` are the stick. The space is a cylinder: the first axis of the cuboid
   is its radius.
   Adapted from Lombyte's project (GPL-3.0) for PAL: src/overlays/l11/gameplay_vendor_0030c788.c, FUN_L11_00313f60. */
void adjust_ship_steering_for_flight_bounds(Moby *moby, float *x, float *y) {
    JetFighterVars *vars = (JetFighterVars *)moby->pvars;
    float pos[4];
    float z, distance, radius, half_height, middle_z, home, top, near, turn;
    unsigned char *hero;
    char *cuboid;
    FastVecScale(pos, &vars->heading, vars->speed * (float)scale_ticks(60));
    FastVecAdd(pos, pos, &moby->pos);
    z = pos[2];
    FastVecSub(pos, pos, &pokitaru_cuboids[vars->bounds_cuboid].pos);
    distance = vector_length_xy(pos);
    radius = vector_length_xy(&pokitaru_cuboids[vars->bounds_cuboid]);
    cuboid = (char *)((vars->bounds_cuboid << 7) + (int)pokitaru_cuboids);
    half_height = ((LevelCuboid *)cuboid)->axis[2].f[2];
    middle_z = ((LevelCuboid *)cuboid)->pos.f[2];
    top = half_height + middle_z;
    home = FastAddRots(fast_atan2(pos[0], pos[1]), 3.141590118408203f);
    if (radius - EDGE_WIDTH < distance) {
        near = (distance - radius + EDGE_WIDTH) / EDGE_WIDTH;
        turn = FastSubRots(home, vars->flight_rot.z);
        if (near > 1.0f)
            near = 1.0f;
        else if (near < 0.0f)
            near = 0.0f;
        if (turn > 0.0f) {
            *x = (-1.0f - *x) * near + *x;
        } else {
            *x = (1.0f - *x) * near + *x;
        }
        hero = g_hero;
        ((Hero *)hero)->ship_flags |= SHIP_IS_STEERED;
    }
    if (top - EDGE_WIDTH < z) {
        float amount, steep;
        amount = (z - top + EDGE_WIDTH) / EDGE_WIDTH;
        steep = (STEEPEST_AT_EDGE - vars->flight_rot.y) / STEEPEST_AT_EDGE;
        if (amount > 1.0f)
            amount = 1.0f;
        else if (amount < 0.0f)
            amount = 0.0f;
        if (steep > 1.0f)
            steep = 1.0f;
        else if (steep < 0.0f)
            steep = 0.0f;
        amount = amount * steep;
        *y = (-1.0f - *y) * amount + *y;
        HERO->ship_flags |= SHIP_IS_STEERED;
    } else if (z < LOWEST_FLIGHT) {
        float amount, steep;
        amount = (LOWEST_FLIGHT - EDGE_WIDTH - z + EDGE_WIDTH) / EDGE_WIDTH;
        steep = (vars->flight_rot.y + STEEPEST_AT_EDGE) / STEEPEST_AT_EDGE;
        if (amount > 1.0f)
            amount = 1.0f;
        else if (amount < 0.0f)
            amount = 0.0f;
        if (steep > 1.0f)
            steep = 1.0f;
        else if (steep < 0.0f)
            steep = 0.0f;
        amount = amount * steep;
        *y = (1.0f - *y) * amount + *y;
        HERO->ship_flags |= SHIP_IS_STEERED;
    }
}

/* ---- Puffoids ---- */

/* A Puffoid (MOBY_CLASS_PUFFOID): a fish with spines that walks on land. */
typedef struct PuffoidVars {
    MobyBlocks blocks; /* 0x000 */
    MobyTargetInfo info; /* 0x020 its velocity is the one of a jump */
    SuckRecord suck; /* 0x060 */
    ColorFade fade; /* 0x110 */
    Knockback knock; /* 0x120 */
    MobyWalk walk; /* 0x180 */
    TargetLock lock; /* 0x1D0 */
    Vec4 home; /* 0x220 it goes back here */
    s32 area_path; /* 0x230 of pokitaru_paths, round its place: it stays inside, and dies when a hit throws it out */
    s32 path; /* 0x234 the way of one that swims; one that hides jumps from its first point to the second */
    s32 start; /* 0x238 enum PuffoidStart */
    f32 range; /* 0x23C how far it sees: 20 for all in the level (measured) */
    u8 pad_240[4];
    s32 taunt_timer; /* 0x244 */
    f32 range_now; /* 0x248 more while a Taunter calls it */
    f32 yaw_offset; /* 0x24C it does not run straight at its target */
    f32 turn_velocity; /* 0x250 */
    s32 boat; /* 0x254 the moby that it jumps on, below 0 none */
    f32 jump_x; /* 0x258 it jumps when it is less far ahead of the middle of the boat than this */
    s32 point; /* 0x25C of its path */
    Vec4 wander_goal; /* 0x260 */
    u8 pad_270[16];
    Manip head; /* 0x280 for the cheat with big heads */
} PuffoidVars;

enum PuffoidStart {
    PUFFOID_ON_LAND = 0, /* also those for a boat */
    PUFFOID_IN_WATER = 1, /* it hides and jumps ashore; the level has none (measured) */
    PUFFOID_ON_PATH = 2 /* it swims round and round; the level has one */
};

enum PuffoidState {
    PUFFOID_STARTS = 0,
    PUFFOID_HIDES = 1,
    PUFFOID_STANDS = 2,
    PUFFOID_WANDERS = 3, /* near its home */
    PUFFOID_CHASES = 4,
    PUFFOID_ATTACKS = 5,
    PUFFOID_GOES_HOME = 6,
    PUFFOID_JUMPS_ASHORE = 7,
    PUFFOID_JUMPS_BACK = 8, /* into the water; nothing starts it */
    PUFFOID_IS_HIT = 9,
    PUFFOID_IS_TAUNTED = 10,
    PUFFOID_DIES = 11,
    PUFFOID_WAITS_FOR_BOAT = 12,
    /* From here to 18 it moves with the boat. */
    PUFFOID_JUMPS_ON_BOAT = 13,
    PUFFOID_BOAT_STANDS = 14,
    PUFFOID_BOAT_CHASES = 15,
    PUFFOID_BOAT_ATTACKS = 16,
    PUFFOID_BOAT_IS_HIT = 17,
    PUFFOID_BOAT_DIES = 18,
    PUFFOID_SWIMS = 19,
    PUFFOID_IN_CANNON = 20 /* Moby.command is the state before */
};

enum PuffoidAnim {
    PUFFOID_ANIM_STAND = 0,
    PUFFOID_ANIM_WALK = 1,
    PUFFOID_ANIM_ATTACK = 2,
    PUFFOID_ANIM_HIT = 3,
    PUFFOID_ANIM_SWIM = 4,
    PUFFOID_ANIM_PUFF_UP = 5,
    PUFFOID_ANIM_BIG = 6,
    PUFFOID_ANIM_SHRINK = 7
};

#define SEA_FLOOR_Z 222.0f /* one that lands lower than this is gone */
#define MAX_PUFFOIDS_ON_BOAT 5

#define TURN_TO(to_x, to_y, accel)                                                             \
    {                                                                                          \
        float *yaw = &moby->rot.z;                                                             \
        float goal_yaw = fast_atan2((to_x) - moby->pos.x, (to_y) - moby->pos.y);               \
        SteerAngleWithVelocity(yaw, goal_yaw, &vars->turn_velocity, g_frame_time_sq * (accel), \
                               g_frame_time_sq * (accel), g_frame_time * DEG(720));            \
    }

#define BLEND_TO(anim, frames)                     \
    if (moby->next_seq != (anim)) {                \
        MobyBlendAnimation(moby, anim, 0, frames); \
    }

/* It starts to run at its target, but up to 30 degrees to one side */
#define START_CHASE(new_state)                                                                 \
    vars->yaw_offset = random_float_between(-(puffoid_chase_heading_offset_limit_degrees_gp),  \
                                            (puffoid_chase_heading_offset_limit_degrees_gp)) * \
                       DEG_TO_RAD;                                                             \
    moby->state = new_state;                                                                   \
    BLEND_TO(PUFFOID_ANIM_WALK, scale_ticks(10))

/* What it stands on takes it along */
#define MOVE_WITH_BOAT \
    RotateWithMoby(moby, (char *)pokitaru_mobys + (vars->boat << 8), &moby->pos, &moby->rot, &moby->pos, &moby->rot);

extern LevelPath *pokitaru_paths[];
extern float puffoid_suck_anims SDATA(puffoid_suck_anims); /* bytes: SuckRecord.anims */
extern float puffoid_scale SDATA(puffoid_scale);
extern float puffoid_attack_range SDATA(puffoid_attack_range);
extern float puffoid_chase_heading_offset_limit_degrees_gp SDATA(puffoid_chase_heading_offset_limit_degrees_gp);
extern float puffoid_jump_horizontal_speed_gp SDATA(puffoid_jump_horizontal_speed_gp); /* metres per second */
extern float l11_puffoid_jump_gravity SDATA(l11_puffoid_jump_gravity);
extern void update_puffoid_damage_and_path_goal();
extern void turn_and_move_puffoid(Moby *moby, float *goal);
extern short count_group_puffoid_mobys_in_states_13_to_17(struct Moby *self);

/* A Puffoid. On land it stands and wanders near its home until it sees the hero (or a decoy) in its area, runs there
   and hurts whoever is near with its spines; it goes home when the target is lost. The ones that belong to a boat wait
   in the sea, jump on the deck as it passes, at most five at a time, and do the same there. The one that swims puffs
   itself up when the hero comes near. Hits throw it away, and in the water that makes bubbles.
   Adapted from Lombyte's project (GPL-3.0) for PAL
   by OpenRAC's tools/port.py: src/overlays/l11/gameplay/vendor/0030c788.c, FUN_L11_00314318. */
void puffoid_update(struct Moby *moby) {
    PuffoidVars *vars = (PuffoidVars *)moby->pvars;
    struct Moby *target;
    float pos[4];
    int i;

    if (moby->state != PUFFOID_IN_CANNON) {
        vars->suck.state = SUCK_FREE;
        update_puffoid_damage_and_path_goal(moby);
    }
    target = vars->lock.moby;
    apply_big_head_cheat(moby, 0, &vars->head, 2.5f);
    if (moby->visible != 0 && fast_vec_dist(&moby->pos, (char *)pokitaru_camera_pos) < 28.0f) {
        set_ground_height_band(moby);
        moby->shadow_range = 22;
    }
    switch (moby->state) {
        /* Once: its values, then one of four starts: on a path in the water, in the water at the shore, near a boat
           or on land. */
        case PUFFOID_STARTS:
            vars->info.health = 2.0f;
            vars->info.max_health = 2;
            vars->info.weight = 1;
            vars->info.aim_height = 0.25f;
            vars->info.look_range = truncate_float_to_s32(8.0f);
            vars->info.look_height = truncate_float_to_s32(2.0f);
            vars->info.wrench_sound = 1;
            vars->suck.anims = (u8 *)&(puffoid_suck_anims);
            MoveCtl_Init(&vars->walk);
            vars->walk.max_step_up = 0.5f;
            vars->walk.max_step_down = 0.5f;
            vars->walk.radius = truncate_float_to_s32(512.0f);
            vars->walk.height = 0.5f;
            vars->walk.flags |= WALK_INTO_WATER;
            if (rand() & 1) {
                moby->flags |= MOBY_MIRRORED;
            }
            if (vars->start == PUFFOID_ON_PATH) {
                moby->state = PUFFOID_SWIMS;
                BLEND_TO(PUFFOID_ANIM_SWIM, scale_ticks(10))
                qcopy(&moby->pos, &pokitaru_paths[vars->path]->points[0]);
                vars->point = 1;
            } else if (vars->start == PUFFOID_IN_WATER) {
                moby->state = PUFFOID_HIDES;
                qcopy(&moby->pos, &pokitaru_paths[vars->path]->points[0]);
                moby->pos.z -= 1.0f;
                qcopy(&vars->home, &pokitaru_paths[vars->path]->points[1]);
            } else if (vars->boat >= 0) {
                moby->state = PUFFOID_WAITS_FOR_BOAT;
                vars->jump_x = random_float_between(-3.0f, 3.0f);
                moby->visible = 0;
                moby->collision = 0;
                moby->flags |= MOBY_HIDDEN;
            } else {
                moby->pos.z = probe_ground_height_under_water(&moby->pos);
                moby->state = PUFFOID_STANDS;
                BLEND_TO(PUFFOID_ANIM_STAND, 5)
                qcopy(&vars->home, &moby->pos);
            }
            break;
        /* In the water, turned to the shore. Jumps there when it has a target. */
        case PUFFOID_HIDES: {
            LevelPath *path = pokitaru_paths[vars->path];
            float yaw = fast_atan2(path->points[1].x - moby->pos.x, path->points[1].y - moby->pos.y);
            SteerAngleWithVelocity(&moby->rot.z, yaw, &vars->turn_velocity, g_frame_time_sq * DEG(500),
                                   g_frame_time_sq * DEG(500), g_frame_time * DEG(720));
            if (vars->lock.result != LOCK_NONE && random_integer_below(9) == 0) {
                moby->state = PUFFOID_JUMPS_ASHORE;
                BLEND_TO(PUFFOID_ANIM_STAND, 5)
                FastVecSub(&vars->info.velocity, &pokitaru_paths[vars->path]->points[1], &moby->pos);
                vec_set_length_xy(&vars->info.velocity, &vars->info.velocity,
                                  (puffoid_jump_horizontal_speed_gp)*g_frame_time);
                vars->info.velocity.z = get_jump_rise_speed(&moby->pos, &pokitaru_paths[vars->path]->points[1], 0,
                                                            (puffoid_jump_horizontal_speed_gp)*g_frame_time,
                                                            -((l11_puffoid_jump_gravity)*g_frame_time_sq));
            }
            break;
        }
        /* In the air. Ashore it stands, in the water it hides again. */
        case PUFFOID_JUMPS_ASHORE:
        case PUFFOID_JUMPS_BACK:
            FastVecAdd(&moby->pos, &moby->pos, &vars->info.velocity);
            vars->info.velocity.z -= (l11_puffoid_jump_gravity)*g_frame_time_sq;
            if (vars->info.velocity.z < 0.0f) {
                float ground;
                qcopy(pos, &moby->pos);
                pos[2] += 1.0f;
                ground = probe_ground_height(pos, 0, 0.5f);
                if (moby->pos.z < ground) {
                    if (moby->state == PUFFOID_JUMPS_ASHORE) {
                        moby->pos.z = ground;
                        moby->state = PUFFOID_STANDS;
                    } else {
                        moby->state = PUFFOID_HIDES;
                        moby->pos.z = ground - 1.0f;
                    }
                }
            }
            break;
        /* Stands. Chases a target, or wanders from time to time while the camera sees it. */
        case PUFFOID_STANDS:
            if (vars->lock.result != LOCK_NONE) {
                START_CHASE(PUFFOID_CHASES)
            } else if ((moby->anim_flags & MOBY_ANIM_LOOPED) && random_integer_below(3) != 0 && moby->visible != 0 &&
                       fast_vec_dist(&moby->pos, (char *)pokitaru_camera_pos) < 32.0f) {
                float angle = random_angle_radians();
                float radius = random_float_between(1.0f, 3.0f);
                vars->wander_goal.f[0] = FastCos(angle) * radius;
                vars->wander_goal.f[1] = FastSin(angle) * radius;
                vars->wander_goal.f[2] = 0.0f;
                FastVecAdd(&vars->wander_goal, &vars->wander_goal, &vars->home);
                moby->state = PUFFOID_WANDERS;
                BLEND_TO(PUFFOID_ANIM_WALK, scale_ticks(10))
            }
            break;
        /* Walks to a random place 1 to 3 from its home. Stands again from time to time. */
        case PUFFOID_WANDERS:
            turn_and_move_puffoid(moby, vars->wander_goal.f);
            if (vars->lock.result != LOCK_NONE) {
                START_CHASE(PUFFOID_CHASES)
            } else if ((moby->anim_flags & MOBY_ANIM_LOOPED) && random_integer_below(3) == 0) {
                moby->state = PUFFOID_STANDS;
                BLEND_TO(PUFFOID_ANIM_STAND, scale_ticks(10))
            }
            break;
        /* Runs to the target and attacks when that is in reach. Goes home without a target. */
        case PUFFOID_CHASES:
            if ((moby->anim_flags & MOBY_ANIM_LOOPED) &&
                vec_distance_xy(&moby->pos, &target->pos) < (puffoid_attack_range)) {
                moby->state = PUFFOID_ATTACKS;
                BLEND_TO(PUFFOID_ANIM_ATTACK, scale_ticks(10))
            } else {
                turn_and_move_puffoid(moby, (float *)&target->pos);
            }
            if (vars->lock.result == LOCK_NONE) {
                moby->state = PUFFOID_GOES_HOME;
            }
            break;
        /* Runs to the Taunter. Then it chases, or goes home when the Taunter has no effect any more. */
        case PUFFOID_IS_TAUNTED:
            FastVecSub(pos, &vars->lock.pos, &moby->pos);
            pos[2] = 0.0f;
            vec_scale_to_length(pos, pos, 2.5f);
            FastVecAdd(pos, pos, &moby->pos);
            /* it stays inside its area */
            if (line_crosses_path(vars->area_path, &moby->pos, pos)) {
                TURN_TO(vars->lock.moby->pos.x, vars->lock.moby->pos.y, DEG(720))
            } else {
                turn_and_move_puffoid(moby, vars->lock.pos.f);
            }
            if (moby->anim_flags & MOBY_ANIM_LOOPED) {
                if (vars->lock.result != LOCK_NONE) {
                    moby->state = PUFFOID_CHASES;
                } else if (vars->taunt_timer == 0) {
                    moby->state = PUFFOID_GOES_HOME;
                }
            }
            break;
        /* Hurts what is near in each frame, and still follows the target. Chases when that is out of reach. */
        case PUFFOID_ATTACKS:
            turn_and_move_puffoid(moby, (float *)&target->pos);
            if ((moby->anim_flags & MOBY_ANIM_LOOPED) &&
                (puffoid_attack_range) < vec_distance_xy(&moby->pos, &target->pos)) {
                moby->state = PUFFOID_CHASES;
                BLEND_TO(PUFFOID_ANIM_WALK, scale_ticks(10))
            } else if (vars->lock.result == LOCK_NONE) {
                moby->state = PUFFOID_GOES_HOME;
            }
            qcopy(pos, &moby->pos);
            pos[2] += 0.333f;
            MobySphereHitDirectional((int)moby, (puffoid_scale) * 0.6f, pos, HIT_HURTS_HERO, 1.0f, 1.0f,
                                     HIT_KIND_WRENCH, 1, 0);
            break;
        /* Walks home and stands there. Chases when it gets a target. */
        case PUFFOID_GOES_HOME:
            if (vec_distance_xy(&moby->pos, &vars->home) < 1.0f) {
                moby->state = PUFFOID_STANDS;
                BLEND_TO(PUFFOID_ANIM_STAND, scale_ticks(10))
            } else if (vars->lock.result != LOCK_NONE) {
                START_CHASE(PUFFOID_CHASES)
            } else {
                turn_and_move_puffoid(moby, vars->home.f);
            }
            if ((moby->anim_flags & MOBY_ANIM_LOOPED) && moby->next_seq != PUFFOID_ANIM_WALK) {
                MobyBlendAnimation(moby, PUFFOID_ANIM_WALK, 0, 5);
            }
            break;
        /* Thrown by a hit. Then it stands, but it is gone when it lies in the sea or outside of its area. */
        case PUFFOID_IS_HIT: {
            int motion = step_moby_motion(moby, &vars->knock);
            if (motion & KNOCK_ANIM_ENDED) {
                LevelPath *area;
                if (moby->pos.z < SEA_FLOOR_Z) {
                    DeleteMoby(moby);
                    return;
                }
                area = pokitaru_paths[vars->area_path];
                if (point_in_path_xy(&moby->pos, area->points, area->count) == 0) {
                    DeleteMoby(moby);
                    return;
                }
                moby->state = PUFFOID_STANDS;
                BLEND_TO(PUFFOID_ANIM_STAND, scale_ticks(10))
                return;
            }
            if (motion & (KNOCK_LOST | KNOCK_NEVER)) {
                DeleteMoby(moby);
                return;
            }
            break;
        }
        /* Thrown by the last hit. Then it explodes. */
        case PUFFOID_DIES:
            if (step_moby_motion(moby, &vars->knock) & (KNOCK_ANIM_ENDED | KNOCK_LOST | KNOCK_NEVER)) {
                clear_vector(pos);
                spawn_small_gold_explosion(moby, &moby->pos, -1, 0.5f, 10.0f);
                DeleteMoby(moby);
                return;
            }
            break;
        /* Waits until the boat passes and there is a place on it, then jumps to one side of the deck. */
        case PUFFOID_WAITS_FOR_BOAT: {
            float basis[16];
            float landing[4];
            if (vars->lock.result != LOCK_NONE &&
                count_group_puffoid_mobys_in_states_13_to_17(moby) < MAX_PUFFOIDS_ON_BOAT) {
                struct Moby *boat = (struct Moby *)((char *)pokitaru_mobys + (vars->boat << 8));
                /* where it is as seen from the boat: x ahead, y to the side */
                matrix_from_basis_rows(basis, &boat->rot_row0);
                FastVecSub(pos, &moby->pos, &boat->pos);
                transform_vector(pos, pos, basis);
                if (pos[0] < vars->jump_x && pos[0] > -3.1f) {
                    float lo;
                    float hi;
                    int frames;
                    landing[0] = pos[0];
                    if (pos[1] > 0.0f) {
                        landing[1] = random_float_between(1.5f, 2.0f);
                    } else {
                        landing[1] = random_float_between(-2.0f, -1.5f);
                    }
                    landing[2] = 1.0f;
                    transform_vector_by_basis(landing, landing, &boat->rot_row0);
                    FastVecAdd(landing, landing, &boat->pos);
                    moby->state = PUFFOID_JUMPS_ON_BOAT;
                    BLEND_TO(PUFFOID_ANIM_WALK, 5)
                    FastVecSub(&vars->info.velocity, landing, &moby->pos);
                    frames = scale_ticks(60);
                    {
                        float distance = FastVecLength(&vars->info.velocity);
                        float speed = (puffoid_jump_horizontal_speed_gp)*g_frame_time;
                        moby->anim_speed = (float)frames * speed / distance;
                        vec_set_length_xy(&vars->info.velocity, &vars->info.velocity, speed);
                    }
                    vars->info.velocity.z =
                        get_jump_rise_speed(&moby->pos, landing, 0, (puffoid_jump_horizontal_speed_gp)*g_frame_time,
                                            -((l11_puffoid_jump_gravity)*g_frame_time_sq));
                    moby->rot.z = fast_atan2(vars->info.velocity.x, vars->info.velocity.y);
                }
            }
            break;
        }
        /* In the air, with the step of the boat added to its own. */
        case PUFFOID_JUMPS_ON_BOAT: {
            PokitaruBoatVars *boat =
                (PokitaruBoatVars *)((struct Moby *)((char *)pokitaru_mobys + (vars->boat << 8)))->pvars;
            FastVecAdd(&moby->pos, &moby->pos, &vars->info.velocity);
            FastVecAdd(&moby->pos, &moby->pos, &boat->ride.step);
            vars->info.velocity.z -= (l11_puffoid_jump_gravity)*g_frame_time_sq;
            if (vars->info.velocity.z < 0.0f) {
                qcopy(pos, &moby->pos);
                pos[2] += 1.0f;
                if (moby->pos.z < probe_ground_height(pos, 0, 0.5f)) {
                    moby->anim_speed = 1.0f;
                    moby->state = PUFFOID_BOAT_STANDS;
                }
            }
            break;
        }
        /* From here to PUFFOID_BOAT_DIES as on land, and it moves with the boat. */
        case PUFFOID_BOAT_STANDS:
            MOVE_WITH_BOAT
            if (vars->lock.result != LOCK_NONE) {
                START_CHASE(PUFFOID_BOAT_CHASES)
            }
            break;
        case PUFFOID_BOAT_CHASES:
            MOVE_WITH_BOAT
            turn_and_move_puffoid(moby, (float *)&target->pos);
            if ((moby->anim_flags & MOBY_ANIM_LOOPED) &&
                vec_distance_xy(&moby->pos, &target->pos) < (puffoid_attack_range)) {
                moby->state = PUFFOID_BOAT_ATTACKS;
                BLEND_TO(PUFFOID_ANIM_ATTACK, scale_ticks(10))
            }
            if (vars->lock.result == LOCK_NONE) {
                moby->state = PUFFOID_BOAT_STANDS;
            }
            break;
        case PUFFOID_BOAT_ATTACKS:
            MOVE_WITH_BOAT
            turn_and_move_puffoid(moby, (float *)&target->pos);
            if ((moby->anim_flags & MOBY_ANIM_LOOPED) &&
                (puffoid_attack_range) < vec_distance_xy(&moby->pos, &target->pos)) {
                moby->state = PUFFOID_BOAT_CHASES;
                BLEND_TO(PUFFOID_ANIM_WALK, scale_ticks(10))
            } else if (vars->lock.result == LOCK_NONE) {
                moby->state = PUFFOID_BOAT_STANDS;
            }
            qcopy(pos, &moby->pos);
            pos[2] += 0.333f;
            MobySphereHitDirectional((int)moby, (puffoid_scale) * 0.6f, pos, HIT_HURTS_HERO, 1.0f, 0.0f,
                                     HIT_KIND_WRENCH, 1, 0);
            break;
        case PUFFOID_BOAT_IS_HIT: {
            int motion;
            MOVE_WITH_BOAT
            motion = step_moby_motion(moby, &vars->knock);
            if (motion & KNOCK_ANIM_ENDED) {
                LevelPath *area;
                if (moby->pos.z < SEA_FLOOR_Z) {
                    DeleteMoby(moby);
                    return;
                }
                area = pokitaru_paths[vars->area_path];
                if (point_in_path_xy(&moby->pos, area->points, area->count) == 0) {
                    DeleteMoby(moby);
                    return;
                }
                moby->state = PUFFOID_BOAT_STANDS;
                BLEND_TO(PUFFOID_ANIM_STAND, scale_ticks(10))
                return;
            }
            if (motion & (KNOCK_LOST | KNOCK_NEVER)) {
                DeleteMoby(moby);
                return;
            }
            break;
        }
        case PUFFOID_BOAT_DIES:
            MOVE_WITH_BOAT
            if (step_moby_motion(moby, &vars->knock) & (KNOCK_ANIM_ENDED | KNOCK_LOST | KNOCK_NEVER)) {
                clear_vector(pos);
                spawn_small_gold_explosion(moby, &moby->pos, -1, 0.5f, 10.0f);
                DeleteMoby(moby);
                return;
            }
            break;
        /* Swims from point to point, below the boat when it has one. */
        case PUFFOID_SWIMS: {
            float step[4];
            float limit;
            float distance;
            qcopy(pos, &pokitaru_paths[vars->path]->points[vars->point]);
            if (vars->boat >= 0) {
                float below = pokitaru_mobys[vars->boat].pos.z - 1.0f;
                if (below < pos[2]) {
                    pos[2] = below;
                }
            }
            TURN_TO(pos[0], pos[1], DEG(720))
            step[0] = FastCos(moby->rot.z) * (g_frame_time + g_frame_time);
            step[1] = FastSin(moby->rot.z) * (g_frame_time + g_frame_time);
            step[2] = pos[2] - moby->pos.z;
            limit = g_frame_time * 4.0f;
            if (step[2] > limit) {
                step[2] = limit;
            } else if (step[2] < -limit) {
                step[2] = -limit;
            }
            MoveMobyWithCollision(moby, step, 0.5f, 0.5f, 0.0f, 16);
            if (fast_vec_dist(pos, &moby->pos) < 1.0f) {
                vars->point = (vars->point + 1) % pokitaru_paths[vars->path]->count;
            }
            /* At the start of each round of the animation: puffs up within 6 of the hero, hurts what is near within
               4 and shrinks beyond 8. */
            if (moby->anim_time == 0.0f) {
                distance = vec_distance_xy(&moby->pos, hero_pos);
                switch (moby->next_seq) {
                    case PUFFOID_ANIM_SWIM:
                        if (distance < 6.0f) {
                            MobyBlendAnimation(moby, PUFFOID_ANIM_PUFF_UP, 0, scale_ticks(10));
                        }
                        break;
                    case PUFFOID_ANIM_BIG:
                        if (distance > 8.0f) {
                            MobyBlendAnimation(moby, PUFFOID_ANIM_SHRINK, 0, scale_ticks(10));
                        } else if (distance < 4.0f) {
                            float middle[4];
                            qcopy(middle, &moby->pos);
                            middle[2] += 0.5f;
                            MobySphereHitDirectional((int)moby, (puffoid_scale) * 0.55f, middle, HIT_HURTS_HERO, 1.0f,
                                                     1.0f, HIT_KIND_WRENCH, 1, 0);
                        }
                        break;
                    case PUFFOID_ANIM_PUFF_UP:
                        MobyBlendAnimation(moby, PUFFOID_ANIM_BIG, 0, scale_ticks(10));
                        break;
                    case PUFFOID_ANIM_SHRINK:
                        MobyBlendAnimation(moby, PUFFOID_ANIM_SWIM, 0, scale_ticks(10));
                        break;
                }
            }
            break;
        }
        /* When the Suck Cannon is done with it, it goes on with what it did before. */
        case PUFFOID_IN_CANNON:
            if (vars->suck.state != SUCK_FREE && CarriedMobyUpdate(moby, &vars->knock)) {
                moby->state = moby->command;
                vars->suck.state = SUCK_FREE;
            }
            break;
    }
    /* Bubbles, while a hit throws it into the water. */
    if (vars->knock.splash != 0.0f) {
        if (moby->state == PUFFOID_IS_HIT || moby->state == PUFFOID_DIES || moby->state == PUFFOID_BOAT_IS_HIT ||
            moby->state == PUFFOID_BOAT_DIES) {
            for (i = 0; i < 3; i++) {
                float velocity[4];
                float angle;
                float speed;
                pos[0] = moby->pos.x + randf_sym(0.0f, 0.2f);
                pos[1] = moby->pos.y + randf_sym(0.0f, 0.2f);
                pos[2] = moby->pos.z + randf_sym(0.0f, 0.2f) + 0.8f;
                angle = random_angle_radians();
                speed = random_float_between(0.2f, 1.3f) * g_frame_time;
                velocity[0] = FastCos(angle) * speed;
                velocity[1] = FastSin(angle) * speed;
                velocity[2] = 0.0f;
                velocity[2] = random_float_between(-0.2f, 0.4f) * g_frame_time;
                spawn_bubble_particle(pos, velocity, random_float_between(2100.0f, 14700.0f), 222.5f);
            }
        }
    }
}

/* When a hit throws one: per second */
extern float puffoid_knock_gravity SDATA(puffoid_knock_gravity);
extern float puffoid_hit_knock_speed_z SDATA(puffoid_hit_knock_speed_z);
extern float puffoid_hit_knock_speed SDATA(puffoid_hit_knock_speed);
extern float puffoid_kill_knock_speed_z SDATA(puffoid_kill_knock_speed_z);
extern float puffoid_kill_knock_speed SDATA(puffoid_kill_knock_speed);
extern float l11_puffoid_horizontal_speed_limit SDATA(l11_puffoid_horizontal_speed_limit);

/* The part of a Puffoid's frame that is the same in all states: one on a boat dies when it is less than half a metre
   above the middle of the boat, and one that waits for a boat appears when the boat starts, and is deleted when the
   boat is at the end and it is still hidden; hits; the Taunter, which calls it from 64 metres further; and the search
   for a target. */
void update_puffoid_damage_and_path_goal(Moby *m) {
    Vec4A v;
    int result;
    float damage;
    PuffoidVars *vars;
    HitMessage *hit;
    int response;

    m->scale = m->pclass->scale * puffoid_scale;
    vars = *(void **)&m->pvars;
    vars->walk.max_speed = l11_puffoid_horizontal_speed_limit * g_frame_time;
    if (vars->boat != -1 && m->state != PUFFOID_DIES && m->state != PUFFOID_IS_HIT && m->state != PUFFOID_BOAT_DIES &&
        m->state != PUFFOID_BOAT_IS_HIT && m->state != PUFFOID_STARTS && m->state != PUFFOID_WAITS_FOR_BOAT &&
        m->state != PUFFOID_JUMPS_ON_BOAT) {
        if (m->pos.z < pokitaru_mobys[vars->boat].pos.z + 0.5f) {
            spawn_small_gold_explosion(m, &m->pos, -1, 0.5f, 10.0f);
            DeleteMoby(m);
        }
    }
    if (m->state == PUFFOID_WAITS_FOR_BOAT && vars->boat != -1) {
        if (is_boat_at_end((char *)pokitaru_mobys + (vars->boat << 8)) != 0 && m->visible == 0) {
            DeleteMoby(m);
            return;
        }
        if (pokitaru_mobys[vars->boat].state >= BOAT_DRIVES) {
            m->visible = 1;
            m->flags &= ~MOBY_HIDDEN;
            m->collision = m->pclass->collision;
        }
    }
    damage = 0.0f;
    hit = MobyGetHitMessage(m, HIT_HURTS_ENEMIES, 0);
    response = ComputeHitResponse(m, hit, &vars->info, 0, &result, &damage, 0, HIT_WEIGHT_OF_TARGET);
    if (result != HIT_RESULT_NONE && m->state != PUFFOID_DIES) {
        vars->info.health -= damage;
        if (((Moby *)hit->source)->oclass == MOBY_CLASS_WRENCH) {
            response = HIT_THROWS;
        }
        if (vars->info.health <= 0.0f) {
            response = HIT_KILLS;
        }
        vars->knock.radius = truncate_float_to_s32(512.0f);
        vars->knock.height = 0.2f;
        vars->knock.drag = 0.0f;
        vars->knock.gravity = puffoid_knock_gravity * g_frame_time_sq;
        vars->knock.flags = 9;
        vars->knock.unk_3D = 0;
        switch (response) {
            case HIT_NOTHING:
                break;
            case HIT_FLASHES:
            case HIT_FLASHES_TARGET:
                vars->fade.color[0] = 250;
                break;
            case HIT_THROWS:
            case HIT_THROWS_UP:
            case HIT_THROWS_FAR:
            case HIT_DROPS:
            case HIT_SHAKES:
            case HIT_SHAKES_UP: {
                float yaw;
                vars->knock.speed = puffoid_hit_knock_speed * g_frame_time;
                vars->knock.rise_speed = puffoid_hit_knock_speed_z * g_frame_time;
                vars->knock.top_anim_time = 7.5f;
                vars->knock.land_anim_time = 11.0f;
                yaw = fast_atan2(m->pos.x - ((Moby *)hit->source)->pos.x, m->pos.y - ((Moby *)hit->source)->pos.y);
                v = *(Vec4A *)&hit->push;
                split_hit_push(&v, &yaw, &vars->knock.speed, &vars->knock.rise_speed);
                InitKnockback(m, &vars->knock, yaw, PUFFOID_ANIM_HIT, 1, 0);
                if (m->state < PUFFOID_WAITS_FOR_BOAT) {
                    m->state = PUFFOID_IS_HIT;
                } else {
                    m->state = PUFFOID_BOAT_IS_HIT;
                }
                vars->fade.color[0] = 120;
                break;
            }
            case HIT_KILLS:
            case HIT_KILLS_AND_THROWS: {
                float yaw;
                m->flags &= ~MOBY_IS_TARGET;
                vars->knock.gravity = puffoid_knock_gravity * g_frame_time_sq;
                vars->knock.speed = puffoid_kill_knock_speed * g_frame_time;
                vars->knock.rise_speed = puffoid_kill_knock_speed_z * g_frame_time;
                vars->knock.top_anim_time = 7.5f;
                vars->knock.land_anim_time = 11.0f;
                yaw = fast_atan2(m->pos.x - ((Moby *)hit->source)->pos.x, m->pos.y - ((Moby *)hit->source)->pos.y);
                v = *(Vec4A *)&hit->push;
                split_hit_push(&v, &yaw, &vars->knock.speed, &vars->knock.rise_speed);
                InitKnockback(m, &vars->knock, yaw, PUFFOID_ANIM_HIT, 1, 0);
                if (m->state < PUFFOID_WAITS_FOR_BOAT) {
                    m->state = PUFFOID_DIES;
                } else {
                    m->state = PUFFOID_BOAT_DIES;
                }
                vars->fade.color[0] = 240;
                SetDeathBits(m, 0, -1);
                break;
            }
            case HIT_IGNORED:
                break;
        }
        StartColorFade(m, &vars->fade);
    }
    m->hit_slot = MOBY_NO_HIT;
    StepColorFade(m, &vars->fade);
    if (vars->taunt_timer != 0) {
        if (m->state == PUFFOID_STANDS || (m->state == PUFFOID_WANDERS && (m->anim_flags & MOBY_ANIM_LOOPED))) {
            m->state = PUFFOID_IS_TAUNTED;
            if (m->next_seq != PUFFOID_ANIM_ATTACK) {
                MobyBlendAnimation(m, PUFFOID_ANIM_ATTACK, 0, scale_ticks(10));
            }
        }
    }
    if (vars->info.taunter != 0) {
        vars->taunt_timer = truncate_float_to_s32(scale_frames(random_float_between(180.0f, 240.0f)));
        vars->info.taunter = 0;
    }
    fast_dec_timer(&vars->taunt_timer);
    if (vars->taunt_timer != 0) {
        vars->range_now = vars->range + 64.0f;
    } else {
        vars->range_now = vars->range;
    }
    if (FindNearestEligibleMoby(vars->range_now, m, &vars->lock, 0, 0, pokitaru_paths[vars->area_path]->points,
                                pokitaru_paths[vars->area_path]->count) != LOCK_NONE) {
        /* one that hides looks from the place where it will land */
        if (m->state == PUFFOID_HIDES) {
            qcopy(&v, &pokitaru_paths[vars->path]->points[1]);
        } else {
            qcopy(&v, &m->pos);
        }
        if (vars->range_now < vec_distance_xy(&v, &vars->lock.pos) || 3.0f < v.z - vars->lock.pos.f[2]) {
            vars->lock.result = LOCK_NONE;
        }
    }
    if (vars->lock.moby == 0) {
        vars->lock.moby = HERO->moby;
        qcopy(&vars->lock.pos, &HERO->motion.pos);
    }
}

/* Turns a Puffoid to a place, off by its yaw_offset, and moves it on, but only in the frames of the animation of
   walking (8 to 22) in which its fins push. */
void turn_and_move_puffoid(Moby *moby, float *goal) {
    PuffoidVars *vars = (PuffoidVars *)moby->pvars;
    float ahead[3];
    char step[16];
    float yaw = fast_atan2(goal[0] - moby->pos.x, goal[1] - moby->pos.y);
    float goal_yaw = FastAddRots(yaw, vars->yaw_offset);
    float frame;
    float accel = g_frame_time_sq * DEG(500);
    SteerAngleWithVelocity(&moby->rot.z, goal_yaw, &vars->turn_velocity, accel, accel, g_frame_time * DEG(720));
    frame = get_moby_anim_frame(moby);
    if (moby->seq == moby->next_seq) {
        if (8.0f < frame && frame < 22.0f) {
            vars->walk.max_speed = l11_puffoid_horizontal_speed_limit * g_frame_time;
            ahead[0] = FastCos(moby->rot.z) * 2;
            ahead[1] = FastSin(moby->rot.z) * 2;
            ahead[2] = 0;
            MobySteerToward(moby, (char *)&vars->walk, ahead, step, 1.0f);
        }
    }
}

/* How many Puffoids of the moby's group are on the boat, or on their way through the air. */
short count_group_puffoid_mobys_in_states_13_to_17(struct Moby *self_) {
    struct Moby *self = (struct Moby *)self_;
    unsigned short *entry;
    short count;
    char *base;

    if (self->group == MOBY_NO_GROUP)
        return 0;
    entry = (unsigned short *)pokitaru_moby_groups[self->group];
    count = 0;
    if (entry == 0)
        return 0;
    base = (char *)pokitaru_mobys;
    for (;;) {
        struct Moby *moby = (struct Moby *)(base + ((*entry & GROUP_INDEX) << 8));
        if (moby->oclass == MOBY_CLASS_PUFFOID) {
            if (moby->state >= PUFFOID_JUMPS_ON_BOAT) {
                if (moby->state < PUFFOID_BOAT_DIES)
                    count++;
            }
        }
        if ((short)*entry++ < 0)
            return count;
    }
}

/* The end of the function above, which the split of the code took for a function of its own. */
INCLUDE_ASM("asm/overlays", func_L11_00317518);

/* Whether a Puffoid cannot fight now, so a boat that waits until the ones at its landing are dead does not count it
   (is_pokitaru_boat_target_group_clear). */
int is_puffoid_unable_to_fight(struct Moby *moby) {
    int state = moby->state;
    if (state == PUFFOID_IN_CANNON || state == PUFFOID_DIES || state == PUFFOID_BOAT_DIES ||
        state == PUFFOID_WAITS_FOR_BOAT)
        return 1;
    return 0;
}

/* KEPT: called with 3 arguments here. */
extern int process_moby_suck_cannon_suction_v(void *, void *, void *) __asm__("func_L00_002DCDA8");

/* SuckHooks.pull of a Puffoid. While the cannon pulls it, its own states stop: the last one is kept in Moby.command.
   The cannon cannot take one that wanders, is taunted, was hit, or is not on its feet.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l11/gameplay/vendor/00315968.c, FUN_L11_00316160. */
int process_puffoid_suck_cannon_suction(struct Moby *moby, void *muzzle, void *cannon) {
    int suck_state = process_moby_suck_cannon_suction_v(moby, muzzle, cannon);
    if (suck_state != SUCK_FREE) {
        if (moby->state == PUFFOID_STANDS || moby->state == PUFFOID_CHASES || moby->state == PUFFOID_ATTACKS ||
            moby->state == PUFFOID_GOES_HOME || moby->state == PUFFOID_BOAT_STANDS ||
            moby->state == PUFFOID_BOAT_CHASES || moby->state == PUFFOID_BOAT_ATTACKS ||
            moby->state == PUFFOID_IN_CANNON) {
            if (moby->state != PUFFOID_IN_CANNON) {
                moby->command = moby->state;
                moby->state = PUFFOID_IN_CANNON;
            }
        } else {
            suck_state = SUCK_FREE;
        }
    } else if (moby->state == PUFFOID_IN_CANNON) {
        moby->state = moby->command;
    }
    return suck_state;
}

/* Another of its SuckHooks, for storing or firing it: does the same with the states. Many copies of it count as one
   function here, and each calls its own one, the fire with (moby, velocity, target, height); so the arguments go on as
   they came (retail touches none of a1, a2 and $f12 before its call). */
void *store_puffoid_in_suck_cannon(Moby *moby, void *velocity, void *target, float height) {
    void *done = store_moby_in_suck_cannon(moby, velocity, target, height);
    if (done != 0) {
        unsigned char state = moby->state;
        if (state != PUFFOID_IN_CANNON) {
            moby->command = state;
            moby->state = PUFFOID_IN_CANNON;
        }
    } else if (moby->state == PUFFOID_IN_CANNON) {
        moby->state = moby->command;
    }
    return done;
}

/* ---- Boards that fold out ---- */

/* Degrees */
extern float two_door_gate_tilt_deg SDATA(two_door_gate_tilt_deg); /* 0 */
extern float two_door_gate_open_angle_deg SDATA(two_door_gate_open_angle_deg); /* -90 */
extern float two_door_gate_door_height SDATA(two_door_gate_door_height); /* -4 metres */

/* A pair of boards (MOBY_CLASS_TWO_DOOR_GATE) */
typedef struct GateVars {
    Moby *left; /* 0x00 */
    Moby *right; /* 0x04 */
    f32 progress; /* 0x08 of this state, 0 to 1 */
    f32 speed; /* 0x0C */
    s32 cuboid; /* 0x10 the hero in it starts the boards */
} GateVars;

enum GateState {
    GATE_STARTS = 0,
    GATE_WAITS = 1,
    GATE_RISES = 2, /* the boards come up, on end */
    GATE_TURNS = 3, /* they turn down by 90 degrees until they lie along the ground, on their edges */
    GATE_FOLDS_OUT = 4, /* they fall flat to the left and to the right */
    GATE_IS_OPEN = 5,
    GATE_TRY_OUT = 6 /* shows the start with the numbers above; nothing starts it */
};

/* What a board has: the hero can stand on it. */
typedef struct GateBoardVars {
    MobyBlocks blocks; /* 0x00 */
    MobyRide ride; /* 0x20 */
} GateBoardVars;

/* Makes one of the two boards, 4 metres below the place of the gate. */
#define MAKE_BOARD(side, side_flags, side_tilt)                    \
    vars->side = CreateMoby(MOBY_CLASS_FOLDING_BOARD);             \
    vars->side->draw_dist = 64;                                    \
    vars->side->visible = 1;                                       \
    vars->side->light = hero.moby->light;                          \
    vars->side->flags = moby->flags | (side_flags);                \
    board = vars->side;                                            \
    qcopy(&board->pos, &moby->pos);                                \
    board->pos.z -= 4.0f;                                          \
    turned = vars->side;                                           \
    qcopy(&turned->rot, &moby->rot);                               \
    {                                                              \
        float tilt = (two_door_gate_tilt_deg) * DEG_TO_RAD;        \
        float angle = (two_door_gate_open_angle_deg) * DEG_TO_RAD; \
        turned->rot.x = side_tilt;                                 \
        vars->side->rot.y = angle;                                 \
    }                                                              \
    board_vars = (GateBoardVars *)vars->side->pvars;               \
    board_vars->blocks.ride = &board_vars->ride;                   \
    board_vars->ride.flags |= MOBY_RIDE_LEDGE;

/* Two boards that make a step of a path: when the hero comes into the cuboid and within 12 metres, they come up out of
   the ground, turn down and fold out to both sides. The level has six of them in a row, all with the same cuboid. */
void two_door_gate_update(Moby *moby) {
    GateVars *vars = (GateVars *)moby->pvars;
    float ahead[4];

    switch (moby->state) {
        case GATE_STARTS: {
            Moby *board;
            Moby *turned;
            GateBoardVars *board_vars;
            moby->scale *= 2.0f;
            MAKE_BOARD(left, MOBY_HAS_BLOCKS, -tilt)
            MAKE_BOARD(right, MOBY_MIRRORED | MOBY_HAS_BLOCKS, tilt)
            moby->state = GATE_WAITS;
            break;
        }
        case GATE_WAITS:
            if (vec_distance_xy(&moby->pos, &hero.motion.pos) < 12.0f &&
                is_point_in_cuboid(&hero.motion.pos, vars->cuboid) != 0) {
                vars->progress = 0.0f;
                moby->state = GATE_RISES;
                Moby_PlaySound(0, 4, vars->left);
            }
            break;
        case GATE_RISES:
            ApproachWithVelocity(&vars->progress, 1.0f, &vars->speed, g_frame_time_sq * 8.0f, g_frame_time_sq * 16.0f,
                                 g_frame_time * 8.0f);
            vec_scale_to_length(ahead, &moby->rot_row0, 0.5f);
            FastVecAdd(&vars->left->pos, &moby->pos, ahead);
            vars->left->pos.z = moby->pos.z + vars->progress * 4.0f - 4.0f;
            FastVecAdd(&vars->right->pos, &moby->pos, ahead);
            vars->right->pos.z = moby->pos.z + vars->progress * 4.0f - 4.0f;
            moby_build_matrix(vars->left);
            moby_build_matrix(vars->right);
            if (vars->progress >= 1.0f) {
                vars->progress = 0.0f;
                moby->state = GATE_TURNS;
            }
            break;
        case GATE_TURNS: {
            float angle;
            ApproachWithVelocity(&vars->progress, 1.0f, &vars->speed, g_frame_time_sq * 10.0f, g_frame_time_sq * 20.0f,
                                 g_frame_time * 10.0f);
            angle = (1.0f - vars->progress) * ((two_door_gate_open_angle_deg)*DEG_TO_RAD);
            vars->left->rot.y = angle;
            vars->right->rot.y = angle;
            moby_build_matrix(vars->left);
            moby_build_matrix(vars->right);
            if (vars->progress >= 1.0f) {
                vars->progress = 0.0f;
                moby->state = GATE_FOLDS_OUT;
            }
            break;
        }
        case GATE_FOLDS_OUT: {
            float angle;
            ApproachWithVelocity(&vars->progress, 1.0f, &vars->speed, g_frame_time_sq * 12.0f, g_frame_time_sq * 24.0f,
                                 g_frame_time * 12.0f);
            vars->left->pos.z = moby->pos.z + vars->progress * 0.25f;
            vars->right->pos.z = moby->pos.z + vars->progress * 0.25f;
            angle = vars->progress * DEG(90);
            vars->left->rot.x = -angle;
            vars->right->rot.x = angle;
            moby_build_matrix(vars->left);
            moby_build_matrix(vars->right);
            if (vars->progress >= 1.0f) {
                vars->progress = 0.0f;
                moby->state = GATE_IS_OPEN;
            }
            break;
        }
        case GATE_IS_OPEN:
            break;
        case GATE_TRY_OUT:
            vec_scale_to_length(ahead, &moby->rot_row0, 0.5f);
            FastVecAdd(&vars->left->pos, &moby->pos, ahead);
            {
                float z = moby->pos.z + (two_door_gate_door_height);
                float tilt = (two_door_gate_tilt_deg)*DEG_TO_RAD;
                float angle = (two_door_gate_open_angle_deg)*DEG_TO_RAD;
                vars->left->pos.z = z;
                vars->left->rot.x = -tilt;
                vars->left->rot.y = angle;
            }
            moby_build_matrix(vars->left);
            FastVecAdd(&vars->right->pos, &moby->pos, ahead);
            {
                float z = moby->pos.z + (two_door_gate_door_height);
                float tilt = (two_door_gate_tilt_deg)*DEG_TO_RAD;
                float angle = (two_door_gate_open_angle_deg)*DEG_TO_RAD;
                vars->right->pos.z = z;
                vars->right->rot.x = tilt;
                vars->right->rot.y = angle;
            }
            moby_build_matrix(vars->right);
            break;
    }
}

/* ---- Oil tankers ---- */

#define TANKER_LINKS 8
#define TANKER_HEALTH 80.0f

/* The front of an oil tanker (MOBY_CLASS_OIL_TANKER_FRONT), which pulls its links behind it */
typedef struct OilTankerVars {
    u8 pad_00[96]; /* blocks and a MobyTargetInfo */
    s32 path; /* 0x60 of pokitaru_paths, while the hero flies */
    s32 count; /* 0x64 links left */
    s32 point; /* 0x68 the front is between this point and the next */
    f32 progress; /* 0x6C from one to the other, 0 to 1 */
    Moby *links[TANKER_LINKS]; /* 0x70 */
    s16 link_points[TANKER_LINKS]; /* 0x90 the same for each link */
    f32 link_progress[TANKER_LINKS]; /* 0xA0 only written */
    f32 gaps[TANKER_LINKS]; /* 0xC0 how many points a link still is behind its place: one before it was shot */
    f32 health; /* 0xE0 of all links together */
    s16 ship_group; /* 0xE4 the Blarg ships round it */
    s16 pad_E6;
    s32 unk_E8; /* 0xE8 -1 in the level; nothing reads it */
    s32 first_path; /* 0xEC before the hero flies: far away */
    LevelPath *now_path; /* 0xF0 */
    s32 voice; /* 0xF4 */
} OilTankerVars;

enum OilTankerState {
    TANKER_STARTS = 0,
    TANKER_FAR = 1, /* until the hero sits in the jet; nothing hurts it */
    TANKER_NEAR = 2
};

/* A link */
typedef struct TankerLinkVars {
    Vec4A last_pos; /* 0x00 */
    Vec4A drift; /* 0x10 what it moved in the last frame before it broke; nothing reads it */
    f32 spin_a; /* 0x20 nothing reads these */
    f32 spin_b; /* 0x24 */
    s32 timer; /* 0x28 it only loses drops while this runs, and makes no second sound */
} TankerLinkVars;

enum TankerLinkState { LINK_FLIES = 0, LINK_BREAKS = 1, LINK_IS_GONE = 2 };

extern void distribute_group_blarg_ship_1319_mobys_along_path(Moby *, int);
extern void update_oil_tanker_link_path_poses(Moby *);
extern void process_oil_tanker_damage_and_destruction(Moby *);
extern void update_oil_tanker_front_path_pose(Moby *);

extern float oil_tanker_path_step SDATA(oil_tanker_path_step); /* points of the path per frame */

/* The front of a tanker: makes its eight links and spreads its Blarg ships along its path; then flies round and round
   with the links behind. When the hero gets into the jet it changes to the path near them, and can be shot. With the
   mission done it is not there. */
void oil_tanker_front_update(Moby *moby) {
    OilTankerVars *vars = (OilTankerVars *)moby->pvars;
    int state = moby->state;
    switch (state) {
        case TANKER_STARTS: {
            LevelPath *path;
            Moby **link;
            short *point;
            float *gap;
            int i;
            distribute_group_blarg_ship_1319_mobys_along_path(moby, vars->path);
            if (((unsigned char *)saved_mission_state)[moby->mission + (g_current_level_index << 4)] == MISSION_DONE) {
                DeleteMoby(moby);
                return;
            }
            moby->update_dist = 255;
            moby->draw_dist = 512;
            path = pokitaru_paths[vars->first_path];
            vars->now_path = path;
            qcopy(&moby->pos, &path->points[0]);
            vars->health = TANKER_HEALTH;
            vars->count = TANKER_LINKS;
            vars->voice = -1;
            vars->point = 0;
            vars->progress = 0.0f;
            moby->state = TANKER_FAR;
            gap = vars->gaps;
            point = vars->link_points;
            link = vars->links;
            for (i = 7; i >= 0; i--) {
                Moby *made = (Moby *)CreateMoby(MOBY_CLASS_OIL_TANKER_LINK);
                Moby *placed;
                *link = made;
                made->draw_dist = 512;
                (*link)->update_dist = 255;
                (*link)->visible = 1;
                (*link)->light = moby->light;
                (*link)->flags = moby->flags & (0xFFFF ^ MOBY_HAS_BLOCKS);
                (*link)->scale = (*link)->pclass->scale * 2.0f;
                placed = *link;
                qcopy(&placed->pos, &moby->pos);
                qcopy(&placed->rot, &moby->rot);
                *point = *(unsigned short *)&vars->now_path->count - 100;
                *gap = 0.0f;
                link++;
                point++;
                gap++;
            }
            return;
        }
        case TANKER_FAR:
            if (HERO->state.current == HERO_STATE_RIDE) {
                float *gap = vars->gaps;
                short *point = vars->link_points;
                int i;
                moby->state = TANKER_NEAR;
                vars->now_path = pokitaru_paths[vars->path];
                vars->point = 0;
                for (i = 7; i >= 0; i--) {
                    *point = *(unsigned short *)&vars->now_path->count - 100;
                    *gap = 0.0f;
                    point++;
                    gap++;
                }
            }
            /* fall through */
        case TANKER_NEAR: {
            float progress = vars->progress + oil_tanker_path_step;
            float *gap;
            Moby **link;
            float *closing;
            int i;
            vars->progress = progress;
            if (1.0f < progress) {
                vars->progress = progress - 1.0f;
                vars->point = (vars->point + 1) % vars->now_path->count;
            }
            gap = vars->gaps;
            link = vars->links;
            closing = gap;
            for (i = 7; i >= 0; i--) {
                float old_gap = *gap;
                ApproachValue(closing, 0.0f, g_frame_time * 5.0f);
                if (old_gap != 0.0f && *gap == 0.0f) {
                    /* it is with the others again */
                    if (*link != 0)
                        Moby_PlaySound(0, 0, *link);
                }
                link++;
                closing++;
                gap++;
            }
            update_oil_tanker_front_path_pose(moby);
            update_oil_tanker_link_path_poses(moby);
            if (moby->state == TANKER_NEAR)
                process_oil_tanker_damage_and_destruction(moby);
            if (voice_is_playing(moby, vars->voice) == 0) {
                vars->voice = Moby_PlaySound(0, 4, moby);
            }
            break;
        }
    }
}

/* Puts the front between two points of its path. Its x axis goes back along the path, to its links; the turn from one
   piece to the next is spread over the whole piece. */
void update_oil_tanker_front_path_pose(Moby *moby) {
    Moby *m = moby;
    OilTankerVars *vars = (OilTankerVars *)m->pvars;
    int i = vars->point;
    LevelPath *path = vars->now_path;
    int count;
    float from[4];
    float to[4];
    float next[4];
    float *p_to;
    float *p_next;
    float yaw, next_yaw, pitch;
    qcopy(from, &path->points[i]);
    count = path->count;
    qcopy(p_to = to, &path->points[(i + 1) % count]);
    qcopy(p_next = next, &path->points[(i + 2) % count]);
    yaw = fast_atan2(from[0] - to[0], from[1] - to[1]);
    next_yaw = fast_atan2(to[0] - next[0], to[1] - next[1]);
    pitch = fast_atan2(vec_distance_xy(from, p_to), to[2] - from[2]);
    m->rot.y = FastAddRots(
        FastSubRots(fast_atan2(vec_distance_xy(p_to, p_next), next[2] - to[2]), pitch) * vars->progress, pitch);
    m->rot.z = FastAddRots(FastSubRots(next_yaw, yaw) * vars->progress, yaw);
    lerp_vector(&m->pos, from, p_to, vars->progress);
}

/* Metres: how far a link is behind the one before it, and from where on that one this is measured */
extern float oil_tanker_link_spacing_gp SDATA(oil_tanker_link_spacing_gp);
#define tanker_link_spacing oil_tanker_link_spacing_gp
extern float oil_tanker_hook_distance_gp SDATA(oil_tanker_hook_distance_gp);
#define tanker_hook_distance oil_tanker_hook_distance_gp
extern int oil_tanker_link_marker_cooldown_frames_gp SDATA(oil_tanker_link_marker_cooldown_frames_gp);
extern int pokitaru_game_mode MACRO_ADDR;

#define TANKER_POINT_SOUND 42.0f /* w of a point where each link makes a sound */

/* Puts the links on the path of the front, each one tanker_link_spacing behind the one before it: from its last point
   it goes on until the next point is nearer than that. A link with a gap is put that many points further back. The
   points are measured from a place on the link before it, tanker_hook_distance from its middle. */
void update_oil_tanker_link_path_poses(Moby *mv) {
    Moby *moby = mv;
    OilTankerVars *vars = (OilTankerVars *)moby->pvars;
    LevelPath *path = vars->now_path;
    float hook[4];
    int i;

    vec_scale_to_length(hook, &moby->rot_row0, (tanker_hook_distance));
    FastVecAdd(hook, hook, &moby->pos);
    for (i = 0; i < vars->count; i++) {
        int from = vars->link_points[i];
        int to = (from + 1) % path->count;
        int next = (from + 2) % path->count;
        float from_distance = fast_vec_dist(&path->points[from], hook);
        float to_distance = fast_vec_dist(&path->points[to], hook);
        float progress;
        Moby *link;
        float yaw, next_yaw, pitch;
        float *p_from, *p_to, *p_next;

        while (to_distance > (tanker_link_spacing)) {
            from = to;
            to = (from + 1) % path->count;
            from_distance = to_distance;
            next = (to + 1) % path->count;
            to_distance = fast_vec_dist(&path->points[to], hook);
        }
        {
            LevelPath *point = (LevelPath *)((char *)path + from * 16);

            if (point->points[0].w == TANKER_POINT_SOUND) {
                TankerLinkVars *link_vars = (TankerLinkVars *)vars->links[i]->pvars;
                if (link_vars->timer == 0) {
                    if (pokitaru_game_mode == GAME_MODE_PLAY) {
                        Moby_PlaySound(2, 0, vars->links[i]);
                    }
                    link_vars->timer = scale_ticks((oil_tanker_link_marker_cooldown_frames_gp));
                }
            }
        }
        if (from_distance > (tanker_link_spacing)) {
            progress = (from_distance - (tanker_link_spacing)) / (from_distance - to_distance);
        } else {
            progress = 0.0f;
        }
        vars->link_points[i] = from;
        vars->link_progress[i] = progress;
        if (vars->gaps[i] != 0.0f) {
            float place = progress - vars->gaps[i];
            int points = truncate_float_to_s32(place);
            place -= (float)truncate_float_to_s32(place);
            if (place < 0.0f) {
                points--;
                place += 1.0f;
            }
            from = (from + points + path->count) % path->count;
            to = (to + points + path->count) % path->count;
            next = (next + points + path->count) % path->count;
            progress = place;
        }
        link = vars->links[i];
        lerp_vector(&link->pos, &path->points[from], &path->points[to], progress);
        qcopy(hook, &vars->links[i]->pos);
        p_from = (float *)((char *)path + from * 16);
        p_to = (float *)((char *)path + to * 16);
        p_next = (float *)((char *)path + next * 16);
        /* 4, 5 and 6: x, y and z of the point */
        yaw = fast_atan2(p_from[4] - p_to[4], p_from[5] - p_to[5]);
        next_yaw = fast_atan2(p_to[4] - p_next[4], p_to[5] - p_next[5]);
        pitch = -fast_atan2(vec_distance_xy(&path->points[to], &path->points[from]), p_from[6] - p_to[6]);
        vars->links[i]->rot.y = FastAddRots(
            FastSubRots(-fast_atan2(vec_distance_xy(&path->points[next], &path->points[to]), p_to[6] - p_next[6]),
                        pitch) *
                progress,
            pitch);
        vars->links[i]->rot.z = FastAddRots(FastSubRots(next_yaw, yaw) * progress, yaw);
        moby_build_matrix(vars->links[i]);
        vec_scale_to_length(hook, &vars->links[i]->rot_row0, (tanker_hook_distance));
        FastVecAdd(hook, hook, &vars->links[i]->pos);
    }
}

extern float oil_tanker_debris_speed SDATA(oil_tanker_debris_speed);
extern float frame_scale MACRO_ADDR;
extern void start_oil_tanker_link_destruction(Moby *link);

/* The three pieces of a broken front, and of a link */
enum TankerPieceClass {
    TANKER_PIECE_1 = 1538,
    TANKER_PIECE_2 = 1539,
    TANKER_PIECE_3 = 1924,
    LINK_PIECE_1 = 1925,
    LINK_PIECE_2 = 1926,
    LINK_PIECE_3 = 1927
};
#define PIECE_TICKS 90
#define PIECE_GRAVITY 12.0f

/* The hits on the links count together: for each eighth of the health one link is gone, and with the last one the
   front. Only one link is taken in a frame. It is always the last of the row that goes: it is put where the link was
   that was hit, and breaks there. The links behind that move up one place, but keep their old place on the path as a
   gap, which then closes.
   Adapted from Lombyte's project (GPL-3.0) for PAL: src/overlays/l11/gameplay/vendor/00315968.c, FUN_L11_00317c98. */
void process_oil_tanker_damage_and_destruction(Moby *tanker) {
    Moby *moby = tanker;
    OilTankerVars *vars = (OilTankerVars *)moby->pvars;
    int i;
    int k;
    int hit_link = -1;
    float damage = 0.0f;
    float velocity[4];

    for (i = 0; i < vars->count; i++) {
        HitMessage *hit = MobyGetHitMessage(vars->links[i], -1, 0);
        if (hit != 0) {
            hit_link = i;
            damage += hit->damage;
            vars->links[i]->hit_slot = MOBY_NO_HIT;
        }
    }
    ApproachValue(&vars->health, 0.0f, damage);
    if (damage != 0.0f && vars->health / TANKER_HEALTH * 8.0f <= (float)(vars->count - 1)) {
        Moby *hit_moby;
        Moby *last;
        help_records[HELP_RECORD_JET_MISSILES].count = 65535; /* no more hints about missiles */
        vars->count--;
        start_oil_tanker_link_destruction(vars->links[vars->count]);
        hit_moby = vars->links[hit_link];
        last = vars->links[vars->count];
        qcopy(&last->pos, &hit_moby->pos);
        qcopy(&last->rot, &hit_moby->rot);
        Moby_PlaySound(1, 0, last);
        if (hit_link < vars->count) {
            float points = vars->link_points[hit_link] - vars->link_points[hit_link + 1];
            int j;
            for (j = hit_link; j < vars->count; j++) {
                vars->gaps[j] = vars->gaps[j + 1];
            }
            vars->gaps[hit_link] += points;
            if (vars->gaps[hit_link] < 0.0f) {
                vars->gaps[hit_link] += (float)vars->now_path->count;
            }
        }
        for (k = hit_link; k < vars->count; k++) {
            vars->link_points[k] = vars->link_points[k + 1];
        }
        if (vars->count == 0) {
            char *pos = (char *)&moby->pos;
            char *rot = (char *)&moby->rot;
            float *no_turn = pokitaru_zero_vec;
            FastVecScale(velocity, &moby->rot_row0, oil_tanker_debris_speed * frame_scale);
            velocity[2] += frame_scale * 0.08f;
            Moby_PlaySound(2, 0, moby);
            spawn_small_explosion(moby, pos, -1, 3.0f, 13.0f);
            SpawnBreakFragment((char *)moby, TANKER_PIECE_1, (float *)pos, rot, scale_ticks(PIECE_TICKS), 0,
                               g_frame_time_sq * PIECE_GRAVITY, velocity, no_turn, no_turn);
            SpawnBreakFragment((char *)moby, TANKER_PIECE_2, (float *)pos, rot, scale_ticks(PIECE_TICKS), 0,
                               g_frame_time_sq * PIECE_GRAVITY, velocity, no_turn, no_turn);
            SpawnBreakFragment((char *)moby, TANKER_PIECE_3, (float *)pos, rot, scale_ticks(PIECE_TICKS), 0,
                               g_frame_time_sq * PIECE_GRAVITY, velocity, no_turn, no_turn);
            DeleteMoby(moby);
        }
    }
}

/* Puts a tanker and its links into `out`, the front first; returns how many. */
int collect_oil_tanker_chain_mobys(Moby *moby, void **out) {
    OilTankerVars *vars = (OilTankerVars *)moby->pvars;
    int i;
    int count = vars->count + 1;
    out[0] = moby;
    for (i = 0; i < vars->count; i++) {
        out[i + 1] = (&vars->links[0])[i];
    }
    return count;
}

/* Spreads the Blarg ships of a tanker's group along its path, with the same number of points between them.
   Adapted from Lombyte's project (the US decompilation): FUN_L11_003180a0. */
void distribute_group_blarg_ship_1319_mobys_along_path(Moby *tanker, int path) {
    Moby *moby = tanker;
    short group = ((OilTankerVars *)moby->pvars)->ship_group;
    u16 *entry = (u16 *)pokitaru_moby_groups[group];
    short count = 0;
    short point = 0;
    short step;
    LevelPath *points;
    u16 value;
    int idx;

    if (entry == 0)
        return;
    do {
        value = *entry;
        idx = value & GROUP_INDEX;
        if (pokitaru_mobys[idx].oclass == MOBY_CLASS_BLARG_SHIP_1319)
            count++;
        entry++;
    } while ((short)value >= 0);

    points = pokitaru_paths[path];
    step = points->count / count;
    entry = (u16 *)pokitaru_moby_groups[group];
    do {
        Moby *ship;
        idx = *entry & GROUP_INDEX;
        ship = (Moby *)((idx << 8) + (u32)pokitaru_mobys);
        if (ship->oclass == MOBY_CLASS_BLARG_SHIP_1319) {
            BlargShipVars *vars = (BlargShipVars *)ship->pvars;
            qcopy_nc(&ship->pos, &points->points[point]);
            vars->point = point;
            vars->path = path;
            vars->progress = 0.0f;
            point += step;
        }
    } while (*(short *)entry++ >= 0);
}

extern int oil_tanker_link_drop_chance_gp SDATA(oil_tanker_link_drop_chance_gp);
extern Vec4 oil_tanker_link_drop_local_offset_gp SDATA(oil_tanker_link_drop_local_offset_gp); /* a vector */
extern float oil_tanker_link_drop_size_min_gp SDATA(oil_tanker_link_drop_size_min_gp);
extern float oil_tanker_link_drop_size_max_gp SDATA(oil_tanker_link_drop_size_max_gp);
extern float oil_tanker_link_drop_random_speed_gp SDATA(oil_tanker_link_drop_random_speed_gp);
extern float oil_tanker_link_fragment_velocity_scale_gp SDATA(oil_tanker_link_fragment_velocity_scale_gp);
extern int pokitaru_free_moby_slot_count SDATA(pokitaru_free_moby_slot_count);
extern char pokitaru_ocean_height[] MACRO_ADDR;

/* KEPT: called with 5 arguments here. */
extern char *spawn_oil_tanker_drop_v(void *, void *, void *, int, float) __asm__("func_L11_0031C210");

/* A link of an oil tanker: for a second after some points of the path it loses drops of what it carries, which start as
   fast as the link, sink and break on the sea (tanker_drop_update), and bursts into three pieces when the front tells
   it to. The front moves it. */
void oil_tanker_link_update(Moby *m) {
    TankerLinkVars *vars = (TankerLinkVars *)m->pvars;
    float pos[4];
    float velocity[4];
    float random[4];
    switch (m->state) {
        case LINK_FLIES:
            if (fast_dec_timer(&vars->timer) == 0 && random_integer_below(oil_tanker_link_drop_chance_gp) == 0 &&
                m->visible != 0 && pokitaru_free_moby_slot_count >= 71) {
                transform_vector_by_basis(pos, &oil_tanker_link_drop_local_offset_gp, &m->rot_row0);
                FastVecAdd(pos, pos, &m->pos);
                random_vector(random, 0.0f, oil_tanker_link_drop_random_speed_gp * g_frame_time);
                FastVecSub(velocity, &m->pos, &vars->last_pos);
                velocity[2] -= g_frame_time + g_frame_time;
                FastVecAdd(velocity, velocity, random);
                spawn_oil_tanker_drop_v(
                    pos, velocity, pokitaru_ocean_height, 0,
                    random_float_between(oil_tanker_link_drop_size_min_gp, oil_tanker_link_drop_size_max_gp));
            }
            qcopy(&vars->last_pos, &m->pos);
            break;
        case LINK_BREAKS:
            spawn_small_explosion(m, &m->pos, -1, 5.0f, 13.0f);
            FastVecScale(pos, &m->rot_row0, oil_tanker_link_fragment_velocity_scale_gp * frame_scale);
            pos[2] += frame_scale * 0.08f;
            SpawnBreakFragment((char *)m, LINK_PIECE_1, &m->pos, &m->rot, scale_ticks(PIECE_TICKS), 0,
                               g_frame_time_sq * PIECE_GRAVITY, pos, pokitaru_zero_vec, pokitaru_zero_vec);
            SpawnBreakFragment((char *)m, LINK_PIECE_2, &m->pos, &m->rot, scale_ticks(PIECE_TICKS), 0,
                               g_frame_time_sq * PIECE_GRAVITY, pos, pokitaru_zero_vec, pokitaru_zero_vec);
            SpawnBreakFragment((char *)m, LINK_PIECE_3, &m->pos, &m->rot, scale_ticks(PIECE_TICKS), 0,
                               g_frame_time_sq * PIECE_GRAVITY, pos, pokitaru_zero_vec, pokitaru_zero_vec);
            m->state = LINK_IS_GONE;
            m->visible = 0;
            m->flags |= MOBY_HIDDEN;
            break;
    }
}

/* Tells a link to break in its next update. */
void start_oil_tanker_link_destruction(Moby *link) {
    Moby *moby = link;
    u8 *vars = moby->pvars;
    moby->state = LINK_BREAKS;
    moby->collision = 0;
    FastVecSub(&((TankerLinkVars *)vars)->drift, &moby->pos, vars);
    ((TankerLinkVars *)vars)->spin_a = random_float_between(20.0f, 60.0f) * DEG_TO_RAD * g_frame_time;
    ((TankerLinkVars *)vars)->spin_b = random_float_between(20.0f, 60.0f) * DEG_TO_RAD * g_frame_time;
}

/* ---- Energy sphere of the Psytcopus ---- */

/* The glowing ball that a Psytcopus makes between its hands and throws (MOBY_CLASS_ENERGY_SPHERE_1297) */
typedef struct EnergySphereVars {
    Vec4A velocity; /* 0x00 */
    u8 layer_phase[4]; /* 0x10 its glow is four pictures over each other; each one fades in and out by itself */
    u8 layer_speed[4]; /* 0x14 1, or 255 for the other way */
    u8 layer_size[4]; /* 0x18 */
    f32 glow; /* 0x1C */
    s32 timer; /* 0x20 until it starts to grow; then how long it flies */
    char *owner; /* 0x24 the Psytcopus */
    s32 frames_left; /* 0x28 until it goes away, unless its Psytcopus sets it again */
} EnergySphereVars;

enum EnergySphereState { SPHERE_GROWS = 1, SPHERE_FLIES = 2 };

#define SPHERE_KEEP_FRAMES 5

extern void spawn_energy_sphere_particles(Moby *moby);
extern void spawn_energy_sphere_spark(Moby *moby);
extern float energy_sphere_particle_scale_target_gp SDATA(energy_sphere_particle_scale_target_gp);

/* The ball: grows to its size in 20 ticks while its Psytcopus holds it (without them it goes away after 5 frames), then
   flies for a second at most and bursts at the first thing it meets. */
void energy_sphere_1297_update(Moby *moby) {
    EnergySphereVars *vars = (EnergySphereVars *)moby->pvars;
    float from[4];
    float *p_from;
    spawn_energy_sphere_particles(moby);
    switch (moby->state) {
        case SPHERE_GROWS:
            if (fast_dec_timer(&vars->timer)) {
                float *glow = *(float **)&moby->pclass;
                float ticks = (float)scale_ticks(20);
                float full_size = ((struct MobyClass *)glow)->scale;
                float step = moby->pclass->scale / ticks;
                glow = &vars->glow;
                ApproachValue(&moby->scale, full_size, step);
                ApproachValue(glow, energy_sphere_particle_scale_target_gp,
                              energy_sphere_particle_scale_target_gp / (float)scale_ticks(20));
            }
            if (fast_dec_timer(&vars->frames_left)) {
                DeleteMoby(moby);
            }
            break;
        case SPHERE_FLIES: {
            char *pos = (unsigned char *)&moby->pos;
            spawn_energy_sphere_spark(moby);
            p_from = from;
            qcopy(p_from, pos);
            FastVecAdd(pos, pos, &vars->velocity);
            if (fast_dec_timer(&vars->timer) || coll_line(p_from, &moby->pos, 0, moby, 0) ||
                coll_sphere_mobys(&moby->pos, 0.333f, 0, *(void **)&vars->owner, 0)) {
                spawn_explosion(moby, ((char *)vars), &moby->pos, 1.5f, 2.0f, 10, 3, 16, 4.0f, 2.0f, 9.0f, 1.0f, -1,
                                15.0f, 1, 1, -1, 0);
                DeleteMoby(moby);
            }
            break;
        }
    }
}

extern void spawn_moby_radial_spark();

/* Makes the ball for a Psytcopus, with 50 sparks that fly in from all round. It starts to grow after `ticks`. */
char *spawn_energy_sphere(char *psytcopus, void *pos, int ticks) {
    Moby *moby = CreateMoby(MOBY_CLASS_ENERGY_SPHERE_1297);
    if (moby != 0) {
        EnergySphereVars *vars;
        unsigned char *layer;
        int i, k, size;
        moby->draw_dist = 64;
        moby->update_dist = 255;
        moby->visible = 1;
        moby->scale = 0.0f;
        vars = (EnergySphereVars *)moby->pvars;
        *(long *)&moby->light = *(long *)&((Moby *)psytcopus)->light;
        moby->state = SPHERE_GROWS;
        qcopy(&moby->pos, pos);
        qcopy(&moby->rot, &((Moby *)psytcopus)->rot);
        clear_vector(&vars->velocity);
        vars->owner = psytcopus;
        layer = &vars->layer_speed[0];
        vars->timer = scale_ticks(ticks);
        vars->frames_left = SPHERE_KEEP_FRAMES;
        euler_rotation_basis(&moby->rot_row0, &moby->rot);
        /* layer[-4] is layer_phase, layer[4] is layer_size */
        for (i = 0, size = 10; i < 4; i++, size += 10, layer++) {
            layer[-4] = random_integer_below(255);
            if (i * (i & 1))
                layer[0] = 255;
            else
                layer[0] = 1;
            layer[4] = size;
        }
        for (k = 49; k >= 0; k--)
            spawn_moby_radial_spark(moby);
    }
    return moby;
}

/* Keeps the ball between the hands of its Psytcopus. */
void hold_energy_sphere(Moby *sphere, void *pos) {
    EnergySphereVars *vars = (EnergySphereVars *)sphere->pvars;
    qcopy(&sphere->pos, pos);
    vars->frames_left = SPHERE_KEEP_FRAMES;
}

/* Throws the ball. */
void throw_energy_sphere(Moby *sphere, void *velocity) {
    EnergySphereVars *vars;
    sphere->state = SPHERE_FLIES;
    vars = (EnergySphereVars *)sphere->pvars;
    qcopy(&vars->velocity, velocity);
    vars->timer = scale_ticks(60);
}

/* The sparks that make the ball: two colours, three times of a particle of type 2, and its size at the start and end */
extern int energy_sphere_spawn_spark_start_color_gp SDATA(energy_sphere_spawn_spark_start_color_gp);
extern int energy_sphere_spawn_spark_end_color_gp SDATA(energy_sphere_spawn_spark_end_color_gp);
extern int energy_sphere_spawn_spark_in_ticks_gp SDATA(energy_sphere_spawn_spark_in_ticks_gp);
extern int energy_sphere_spawn_spark_mid_ticks_gp SDATA(energy_sphere_spawn_spark_mid_ticks_gp);
extern int energy_sphere_spawn_spark_out_ticks_gp SDATA(energy_sphere_spawn_spark_out_ticks_gp);
extern float energy_sphere_spawn_spark_start_size_gp SDATA(energy_sphere_spawn_spark_start_size_gp);
extern float energy_sphere_spawn_spark_end_size_gp SDATA(energy_sphere_spawn_spark_end_size_gp);
extern int energy_sphere_spark_texture_gp SDATA(energy_sphere_spark_texture_gp);

/* One spark: starts 2.5 to 3 metres away in a random direction across the moby and gets to its middle at the end of its
   life. */
void spawn_moby_radial_spark(Moby *m) {
    float start[4];
    float way[4];
    float side[4];
    float velocity[4];
    float end_velocity[4];
    float radius = random_float_between(2.5f, 3.0f);
    float angle = random_angle_radians();
    vec_scale_to_length(side, &m->rot_row1, radius * FastSin(angle));
    vec_scale_to_length(way, &m->rot_row2, radius * FastCos(angle));
    FastVecAdd(way, way, side);
    FastVecSub(start, &m->pos, way);
    FastVecScale(velocity, way,
                 1.0f /
                     (float)scale_ticks(energy_sphere_spawn_spark_in_ticks_gp + energy_sphere_spawn_spark_mid_ticks_gp +
                                        energy_sphere_spawn_spark_out_ticks_gp));
    qcopy(end_velocity, velocity);
    velocity[3] = energy_sphere_spawn_spark_start_size_gp;
    end_velocity[3] = energy_sphere_spawn_spark_end_size_gp;
    PartType02Spawn(start, velocity, end_velocity, energy_sphere_spawn_spark_start_color_gp,
                    energy_sphere_spawn_spark_end_color_gp, energy_sphere_spawn_spark_in_ticks_gp,
                    energy_sphere_spawn_spark_mid_ticks_gp, energy_sphere_spawn_spark_out_ticks_gp,
                    energy_sphere_spark_texture_gp);
}

extern unsigned char *spawn_timed_sprite_particle_v(float size, void *pos, int color, unsigned char phase, int texture,
                                                    int, int, int) __asm__("func_L00_00273E08");
/* KEPT: colours, declared as shorts for the same code */
extern short energy_sphere_particle_color_end_gp, energy_sphere_particle_color_start_gp;

/* The glow of the ball in this frame: four round pictures one behind the other, the bigger ones farther from the
   camera. */
void spawn_energy_sphere_particles(Moby *moby) {
    float layer_pos[4];
    float step[4];
    EnergySphereVars *vars = (EnergySphereVars *)moby->pvars;
    unsigned char *layer;
    float *pos = (float *)&moby->pos;
    int i;
    FastVecSub(layer_pos, pokitaru_camera_pos, pos);
    layer = &vars->layer_phase[0];
    vec_scale_to_length(layer_pos, layer_pos, -0.3f);
    vec_scale_to_length(step, layer_pos, 0.1f);
    FastVecAdd(layer_pos, layer_pos, pos);
    for (i = 0; i < 4; i++) {
        int color = FastTweenColor(*(int *)&energy_sphere_particle_color_start_gp,
                                   *(int *)&energy_sphere_particle_color_end_gp, (float)i * 0.333f);
        unsigned char phase;
        /* layer[4] is layer_speed, layer[8] is layer_size */
        layer[0] += layer[4];
        phase = truncate_float_to_s32((float)layer[0]);
        spawn_timed_sprite_particle_v(vars->glow * IntToFloat(layer[8]) * 0.025f, layer_pos, color, phase, 53, 1, 2, 0);
        layer++;
        FastVecAdd(layer_pos, layer_pos, step);
    }
}

/* The sparks behind the flying ball. Speeds are per second, w is the size. */
extern float energy_sphere_spark_speed_min_gp SDATA(energy_sphere_spark_speed_min_gp);
extern float energy_sphere_spark_speed_max_gp SDATA(energy_sphere_spark_speed_max_gp);
extern float energy_sphere_spark_start_size_gp SDATA(energy_sphere_spark_start_size_gp);
extern float energy_sphere_spark_end_size_gp SDATA(energy_sphere_spark_end_size_gp);
extern int energy_sphere_spark_color_range_start_gp SDATA(energy_sphere_spark_color_range_start_gp);
extern int energy_sphere_spark_color_range_end_gp SDATA(energy_sphere_spark_color_range_end_gp);
extern int energy_sphere_spark_in_ticks_gp SDATA(energy_sphere_spark_in_ticks_gp);
extern int energy_sphere_spark_mid_ticks_gp SDATA(energy_sphere_spark_mid_ticks_gp);
extern int energy_sphere_spark_out_ticks_gp SDATA(energy_sphere_spark_out_ticks_gp);

/* One spark of the flying ball, with a random way and colour. */
void spawn_energy_sphere_spark(Moby *moby) {
    float velocity[4];
    float end_velocity[4];
    int color;
    int end_color;
    random_vector(velocity, energy_sphere_spark_speed_min_gp * g_frame_time,
                  energy_sphere_spark_speed_max_gp * g_frame_time);
    random_vector(end_velocity, energy_sphere_spark_speed_min_gp * g_frame_time,
                  energy_sphere_spark_speed_max_gp * g_frame_time);
    velocity[3] = energy_sphere_spark_start_size_gp;
    end_velocity[3] = energy_sphere_spark_end_size_gp;
    color = FastTweenColor(energy_sphere_spark_color_range_start_gp, energy_sphere_spark_color_range_end_gp,
                           random_float_between(0.0f, 1.0f));
    end_color = FastTweenColor(energy_sphere_spark_color_range_start_gp, energy_sphere_spark_color_range_end_gp,
                               random_float_between(0.0f, 1.0f));
    PartType02Spawn(&moby->pos, velocity, end_velocity, color, end_color, energy_sphere_spark_in_ticks_gp,
                    energy_sphere_spark_mid_ticks_gp, energy_sphere_spark_out_ticks_gp, energy_sphere_spark_texture_gp);
}

/* ---- Blarg ships ---- */

/* The two guns of a Blarg ship, seen from the ship */
extern char blarg_ship_positive_y_local_shot_offset[];
extern char blarg_ship_negative_y_local_shot_offset[];
extern float blarg_ship_shot_speed_gp SDATA(blarg_ship_shot_speed_gp); /* 32 metres per second */

#define BLARG_SHIP_NEAR 32.0f /* metres: one on its path does not show itself when the jet is nearer */

/* A shot-down ship leaves something for the jet: health or ammo, each as often as the other. */
#define DROP_CRATE                                                                       \
    if (random_integer_below(2)) {                                                       \
        spawn_ship_crate(&moby->pos, pokitaru_zero_vec, MOBY_CLASS_SHIP_CRATE_HEALTH);   \
    } else {                                                                             \
        spawn_ship_crate(&moby->pos, pokitaru_zero_vec, MOBY_CLASS_SHIP_CRATE_MISSILES); \
    }

/* A Blarg ship. Most fly round on the path of an oil tanker, each on a side of the path of its own, and come back some
   time after they were shot down. Four wait hidden (BlargShipVars.hunter): during the battle the jet calls them one by
   one (activate_listed_blarg_ship); each takes a corner of the picture, stays there and fires until it is shot or the
   camera loses it. What a hit does is in update_moby_hit_stats_and_state, the flight on a path in
   update_moby_path_transform. src/overlays/l17_fleet/robot_dog_and_shuttle.c has the same function for the Blarg ships
   of the Fleet. */
void FlyingCraftUpdate(Moby *moby) {
    float to_goal[4];
    float goal[4];
    float hero_step[4];
    float view_rot[4];
    float ahead[4];
    float side[4];
    float up[4];
    float to_hero[4];
    float shot_way[4];
    float shot_velocity[4];
    float gun[4];
    float aim[4];
    float moved;
    BlargShipVars *vars = (BlargShipVars *)moby->pvars;
    float corner;
    float distance;
    char *shot;

    update_moby_hit_stats_and_state(moby);
    switch (moby->state) {
        case BLARG_SHIP_STARTS:
            moby->draw_dist = 255;
            moby->update_dist = 255;
            if (vars->hunter == 0) {
                moby->state = BLARG_SHIP_ON_PATH;
                vars->speed = randf_sym(0.3f, 0.5f);
                vars->side_angle = random_angle_radians();
                vars->side_turn = randf_sym(60.0f, 120.0f) * DEG_TO_RAD * g_frame_time;
                vars->side_distance = random_float_between(8.0f, 12.0f);
            } else {
                moby->state = BLARG_SHIP_WAITS;
                moby->collision = 0;
                moby->flags |= MOBY_HIDDEN;
            }
            break;
        case BLARG_SHIP_ON_PATH:
        case BLARG_SHIP_SHOT_DOWN:
            update_moby_trail_points(moby);
            vars->progress += vars->speed;
            if (vars->progress > 1.0f) {
                vars->progress -= 1.0f;
                vars->point = (vars->point + 1) % pokitaru_paths[vars->path]->count;
            } else if (vars->progress < 0.0f) {
                vars->progress += 1.0f;
                vars->point = (vars->point + pokitaru_paths[vars->path]->count - 1) % pokitaru_paths[vars->path]->count;
            }
            /* BUG: the sum is thrown away, so the ship stays on one side of the path and does not circle round it. */
            FastAddRots(vars->side_angle, vars->side_turn);
            update_moby_path_transform(moby);
            if (moby->state == BLARG_SHIP_SHOT_DOWN) {
                spawn_small_explosion(moby, &moby->pos, -1, 2.0f, 13.0f);
                DROP_CRATE
                Moby_PlaySound(1, 0, moby);
                help_records[HELP_RECORD_JET_MISSILES].count = 65535; /* no more hints about missiles */
                moby->state = BLARG_SHIP_AWAY;
                moby->collision = 0;
                moby->flags |= MOBY_HIDDEN;
            } else if (moby->visible == 0) {
                if (fast_vec_dist(&moby->pos, &HERO->motion.pos) < BLARG_SHIP_NEAR) {
                    moby->state = BLARG_SHIP_AWAY;
                    moby->collision = 0;
                    moby->flags |= MOBY_HIDDEN;
                }
            }
            break;
        case BLARG_SHIP_AWAY:
            qcopy(to_goal, &moby->pos);
            to_goal[3] = 3.0f;
            if (FastBSphereCheck(&moby->pos, 512.0f) == -1) {
                if (fast_vec_dist(&moby->pos, &HERO->motion.pos) > BLARG_SHIP_NEAR) {
                    vars->away_timer += 1;
                    if (scale_ticks(60) < vars->away_timer) {
                        moby->state = BLARG_SHIP_ON_PATH;
                        if (moby->next_seq) {
                            MobyBlendAnimation(moby, 0, 0, scale_ticks(10));
                        }
                        moby->flags &= ~MOBY_HIDDEN;
                        moby->collision = moby->pclass->collision;
                    }
                } else {
                    vars->away_timer = 0;
                }
            } else {
                vars->away_timer = 0;
            }
            break;
        case BLARG_SHIP_WAITS:
            break;
        case BLARG_SHIP_HUNTS:
            /* its place: 20 metres in front of the camera, 8 metres out in its corner */
            moved = 0.0f;
            qcopy(view_rot, pokitaru_camera_rot);
            view_rot[0] = 0.0f;
            if (view_rot[1] > DEG(15)) {
                view_rot[1] = DEG(15);
            } else if (view_rot[1] < -DEG(15)) {
                view_rot[1] = -DEG(15);
            }
            euler_rotation_basis(ahead, view_rot);
            FastVecSub(hero_step, &HERO->motion.pos, &vars->hero_pos);
            qcopy(&vars->hero_pos, &HERO->motion.pos);
            FastVecAdd(&moby->pos, &moby->pos, hero_step);
            corner = FastAddRots(DEG(45), (float)vars->hunter * DEG(90));
            vec_scale_to_length(to_goal, side, FastSin(corner) * 8.0f);
            FastVecAdd(goal, pokitaru_camera_pos, to_goal);
            vec_scale_to_length(to_goal, up, FastCos(corner) * 8.0f);
            FastVecAdd(goal, goal, to_goal);
            vec_scale_to_length(to_goal, ahead, 20.0f);
            FastVecAdd(goal, goal, to_goal);
            FastVecSub(to_goal, goal, &moby->pos);
            distance = FastVecLength(to_goal);
            /* Moby.command is 1 until it was at its place once, or for two seconds in view: then it is faster */
            if (HERO->ship_flags & SHIP_IS_STEERED) {
                ApproachWithVelocity(&moved, distance, &vars->speed, g_frame_time_sq + g_frame_time_sq,
                                     g_frame_time_sq * 20.0f, g_frame_time);
            } else if (moby->command) {
                ApproachWithVelocity(&moved, distance, &vars->speed, g_frame_time_sq + g_frame_time_sq,
                                     g_frame_time_sq * 20.0f, g_frame_time * 15.0f);
            } else {
                ApproachWithVelocity(&moved, distance, &vars->speed, g_frame_time_sq + g_frame_time_sq,
                                     g_frame_time_sq * 20.0f, g_frame_time * 5.0f);
            }
            ClampVectorLength(to_goal, vars->speed);
            FastVecAdd(&moby->pos, &moby->pos, to_goal);
            if (moby->command) {
                if (moby->visible) {
                    vars->seen_timer += 1;
                }
                if (fast_vec_dist(goal, &moby->pos) < 2.0f) {
                    moby->command = 0;
                } else if (scale_ticks(120) < vars->seen_timer) {
                    moby->command = 0;
                }
            } else {
                float *hero_pos = (float *)&HERO->motion.pos;
                float *yaw = &moby->rot.z;
                float *pitch = &moby->rot.y;
                float goal_angle;
                FastVecSub(to_hero, hero_pos, &moby->pos);
                goal_angle = fast_atan2(to_hero[0], to_hero[1]);
                SteerAngleWithVelocity(yaw, goal_angle, &vars->yaw_speed, g_frame_time_sq * DEG(720),
                                       g_frame_time_sq * DEG(720), g_frame_time * DEG(720));
                goal_angle = -fast_atan2(vector_length_xy(to_hero), to_hero[2]);
                SteerAngleWithVelocity(pitch, goal_angle, &vars->pitch_speed, g_frame_time_sq * DEG(720),
                                       g_frame_time_sq * DEG(720), g_frame_time * DEG(720));
                /* a shot every tenth frame, from one gun and then the other; its aim gets better with each */
                if (pokitaru_frame_count % 10 == 0) {
                    Moby_PlaySound(2, 0, moby);
                    ApproachValue(&vars->lead, 0.0f, 0.25f);
                    vec_scale_to_length(aim, hero_step, vars->lead);
                    FastVecAdd(aim, aim, hero_pos);
                    if (pokitaru_frame_count % 20 == 0) {
                        transform_vector_by_basis(gun, blarg_ship_positive_y_local_shot_offset, &moby->rot_row0);
                    } else {
                        transform_vector_by_basis(gun, blarg_ship_negative_y_local_shot_offset, &moby->rot_row0);
                    }
                    FastVecAdd(gun, gun, &moby->pos);
                    FastVecSub(shot_way, aim, gun);
                    vec_scale_to_length(shot_velocity, shot_way, blarg_ship_shot_speed_gp * g_frame_time);
                    FastVecAdd(shot_velocity, shot_velocity, hero_step);
                    shot = spawn_blarg_ship_shot((int)moby, shot_velocity, gun, 128.0f, -1.0f, 10.0f);
                    if (shot) {
                        FastVecSub(shot_velocity, shot_velocity, hero_step);
                        ((Moby *)shot)->rot.y = -fast_atan2(vector_length_xy(shot_velocity), shot_velocity[2]);
                        ((Moby *)shot)->rot.z = fast_atan2(shot_velocity[0], shot_velocity[1]);
                    }
                }
                if (moby->visible == 0) {
                    moby->state = BLARG_SHIP_WAITS;
                    moby->collision = 0;
                    moby->flags |= MOBY_HIDDEN;
                }
            }
            break;
        case BLARG_SHIP_HUNTER_HIT:
            help_records[HELP_RECORD_JET_MISSILES].count = 65535;
            FastVecSub(to_goal, &HERO->motion.pos, &vars->hero_pos);
            qcopy(&vars->hero_pos, &HERO->motion.pos);
            FastVecAdd(&moby->pos, &moby->pos, to_goal);
            spawn_small_explosion(moby, &moby->pos, -1, 2.0f, 13.0f);
            DROP_CRATE
            Moby_PlaySound(1, 0, moby);
            moby->state = BLARG_SHIP_WAITS;
            moby->collision = 0;
            moby->flags |= MOBY_HIDDEN;
            break;
    }
}

/* How many Blarg ships of a group hunt the hero now. Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's
   tools/port.py: src/overlays/l11/gameplay/vendor/00315968.c, FUN_L11_0031a758. */
short count_hunting_blarg_ships(int group) {
    short *entry = pokitaru_moby_groups[group];
    short found = 0;
    short count = 0;
    char *base = (char *)pokitaru_mobys;
    do {
        Moby *moby = (Moby *)(((entry[0] & GROUP_INDEX) << 8) + (int)base);
        if (moby->oclass == MOBY_CLASS_BLARG_SHIP_1319 && moby->state == BLARG_SHIP_HUNTS) {
            found = ++count;
        }
    } while (*entry++ >= 0);
    return found;
}

/* Sends one Blarg ship of a group that waits after the hero: it appears at its corner of the picture. Each ship that
   waits has one chance in ten, so it can also be none; returns the ship or 0. */
char *activate_listed_blarg_ship(int group) {
    short *entry = pokitaru_moby_groups[group];
    float offset[4], pos[4], rot[4], ahead[4], side[4], up[4];
    do {
        int index = *entry & GROUP_INDEX;
        if (((Moby *)((index << 8) + (int)pokitaru_mobys))->oclass == MOBY_CLASS_BLARG_SHIP_1319 &&
            ((Moby *)((index << 8) + (int)pokitaru_mobys))->state == BLARG_SHIP_WAITS &&
            random_integer_below(10) == 0) {
            Moby *ship;
            BlargShipVars *vars;
            float corner;
            ship = (Moby *)((char *)(int)pokitaru_mobys + (index << 8));
            vars = (BlargShipVars *)ship->pvars;
            qcopy(rot, pokitaru_camera_rot);
            rot[0] = 0;
            if (rot[1] > DEG(10))
                rot[1] = DEG(10);
            else if (rot[1] < -DEG(10))
                rot[1] = -DEG(10);
            euler_rotation_basis(ahead, rot);
            corner = FastAddRots(DEG(45), (float)vars->hunter * DEG(90));
            vec_scale_to_length(offset, side, FastSin(corner) * 12.0f);
            FastVecAdd(pos, pokitaru_camera_pos, offset);
            vec_scale_to_length(offset, up, FastCos(corner) * 12.0f);
            FastVecAdd(pos, pos, offset);
            vec_scale_to_length(offset, ahead, 6.0f);
            FastVecAdd(pos, pos, offset);
            qcopy(&vars->hero_pos, &HERO->motion.pos);
            qcopy(&ship->pos, pos);
            ship->state = BLARG_SHIP_HUNTS;
            ship->command = 1;
            vars->speed = g_frame_time * 20.0f;
            vars->seen_timer = 0;
            vars->lead = 5.0f;
            if (ship->next_seq != 0)
                MobyBlendAnimation(ship, 0, 0, scale_ticks(10));
            ship->flags &= ~MOBY_HIDDEN;
            ship->collision = ship->pclass->collision;
            return (char *)ship;
        }
    } while (*entry++ >= 0);
    return 0;
}

/* ---- Skill point for a cleared group ---- */

#define SKILL_POINT_OOM_OOM_BOXES 19

typedef struct ClearedGroupVars {
    s32 unk_00; /* 0x00 -1: it deletes itself; the one of the level has 36 */
    s32 group; /* 0x04 the one of the level: 13, 21 of its 66 oom-oom boxes */
} ClearedGroupVars;

/* MOBY_CLASS_CLEARED_GROUP_DIALOGUE_1350, which nobody sees: gives the skill point when all mobys of its group are
   gone. */
void cleared_group_dialogue_update(char *moby) {
    ClearedGroupVars *vars = (ClearedGroupVars *)((Moby *)moby)->pvars;
    if (vars->unk_00 == -1) {
        DeleteMoby(moby);
    } else if (vars->group != -1 && count_active_moby_group_members(vars->group, -1) == 0) {
        unsigned char *points = gSkillPoints;
        if (points[SKILL_POINT_OOM_OOM_BOXES] == 0) {
            points[SKILL_POINT_OOM_OOM_BOXES] = 1;
            Moby_PlayCommonSound(1, 0, 0);
            queue_dialogue_message(TEXT_GOT_SKILL_POINT, -1);
        }
    }
}

/* ---- Drops of the oil tankers ---- */

/* A drop of what an oil tanker carries */
typedef struct TankerDropVars {
    Vec4A velocity; /* 0x00 */
    u8 pad_10[18];
    s16 hidden_ticks; /* 0x22 since the camera saw it last */
    f32 *surface; /* 0x24 the height of the sea */
} TankerDropVars;

enum TankerDropState { DROP_FALLS = 1, DROP_SINKS = 2 };

/* Per second */
extern float tanker_drop_fall_gravity_gp SDATA(tanker_drop_fall_gravity_gp); /* 15 */
#define drop_fall_gravity tanker_drop_fall_gravity_gp
extern float tanker_drop_sink_gravity_gp SDATA(tanker_drop_sink_gravity_gp); /* 5 */
#define drop_sink_gravity tanker_drop_sink_gravity_gp
extern float tanker_drop_brake_gp SDATA(tanker_drop_brake_gp); /* 4 */
#define drop_brake tanker_drop_brake_gp
extern float tanker_drop_speed_left_in_water_gp SDATA(tanker_drop_speed_left_in_water_gp); /* 0.25 */
#define drop_speed_left_in_water tanker_drop_speed_left_in_water_gp
extern int tanker_drop_spark_chance_gp SDATA(tanker_drop_spark_chance_gp); /* 3 */
#define drop_spark_chance tanker_drop_spark_chance_gp
extern float tanker_drop_bubble_size SDATA(tanker_drop_bubble_size);
extern int tanker_drop_bubble_color_a_gp SDATA(tanker_drop_bubble_color_a_gp);
extern int tanker_drop_bubble_color_b_gp SDATA(tanker_drop_bubble_color_b_gp);
extern void spawn_tanker_drop_spark(char *);
extern void spawn_tanker_drop_surface_effects(char *, float *, int, int);

/* The drop falls to the sea with sparks behind it, makes a splash, and sinks slowly while it gets smaller for a second
   and gives off bubbles. It is gone at once when the camera does not see it for 15 ticks. */
void tanker_drop_update(char *m) {
    struct Moby *moby = (struct Moby *)m;
    TankerDropVars *vars = (TankerDropVars *)moby->pvars;
    float rise[4];
    float speed;
    float shrink;
    Particle *bubble;

    if (moby->visible == 0) {
        if (++vars->hidden_ticks > scale_ticks(15)) {
            DeleteMoby(m);
            return;
        }
    } else {
        vars->hidden_ticks = 0;
    }
    switch (moby->state) {
        case DROP_FALLS:
            vars->velocity.z -= drop_fall_gravity * g_frame_time_sq;
            if (*vars->surface + 3.0f < moby->pos.z) {
                if (random_integer_below(drop_spark_chance) == 0) {
                    spawn_tanker_drop_spark(m);
                }
            }
            if (moby->pos.z < *vars->surface) {
                FastVecScale(&vars->velocity, &vars->velocity, drop_speed_left_in_water);
                moby->state = DROP_SINKS;
                spawn_tanker_drop_surface_effects(m, vars->surface, 8, 4);
            }
            break;
        case DROP_SINKS:
            vars->velocity.z -= drop_sink_gravity * g_frame_time_sq;
            shrink = moby->pclass->scale / (float)scale_ticks(60);
            if ((pokitaru_frame_count & 3) == 0) {
                spawn_tanker_drop_surface_effects(m, vars->surface, 0, 1);
                random_vector(rise, 0.0f, g_frame_time);
                rise[2] = absolute_float(rise[2]);
                bubble = (Particle *)spawn_bubble_particle(&moby->pos, rise, tanker_drop_bubble_size, *vars->surface);
                if (bubble != 0) {
                    bubble->color = FastTweenColor(tanker_drop_bubble_color_a_gp, tanker_drop_bubble_color_b_gp,
                                                   random_float_between(0.0f, 1.0f));
                }
            }
            ApproachValue(&moby->scale, 0.0f, shrink);
            if (moby->scale == 0.0f) {
                DeleteMoby(m);
                return;
            }
            break;
    }
    FastVecAdd(&moby->pos, &moby->pos, &vars->velocity);
    speed = vector_length_xy(&vars->velocity);
    ApproachValue(&speed, 0.0f, drop_brake * g_frame_time_sq);
    vec_set_length_xy(&vars->velocity, &vars->velocity, speed);
}

/* Makes a drop that starts at `pos`; `surface` points to the height of the sea. The caller gives one argument more, a 0
   that nothing reads. */
char *spawn_oil_tanker_drop(void *pos, void *velocity, void *surface, float scale) {
    Moby *moby = (Moby *)CreateMoby(MOBY_CLASS_OIL_TANKER_DROP);
    if (moby != 0) {
        TankerDropVars *vars = (TankerDropVars *)moby->pvars;
        moby->state = DROP_FALLS;
        qcopy(&moby->pos, pos);
        moby->rot.x = random_angle_radians();
        moby->rot.z = random_angle_radians();
        moby->draw_dist = 255;
        moby->update_dist = 255;
        moby->visible = 1;
        moby->scale = moby->pclass->scale * scale;
        vars->surface = surface;
        qcopy(&vars->velocity, velocity);
    }
    return (char *)moby;
}

extern int tanker_drop_ring_color_a_gp SDATA(tanker_drop_ring_color_a_gp);
extern int tanker_drop_ring_color_b_gp SDATA(tanker_drop_ring_color_b_gp);

/* What a drop does to the sea: `drops` drops of water fly up from it, and `rings` rings spread on the surface, the
   first of which turns the other way. */
void spawn_tanker_drop_surface_effects(char *m, float *surface, int drops, int rings) {
    float v[4];
    int i;
    for (i = 0; i < drops; i++) {
        float angle = random_angle_radians();
        float speed = random_float_between(g_frame_time * 0.0f, g_frame_time * 6.0f);
        int ticks;
        v[0] = FastCos(angle) * speed;
        v[1] = FastSin(angle) * speed;
        v[2] = random_float_between(g_frame_time * 3.0f, g_frame_time * 6.5f);
        ticks = random_int_between(90, 120);
        spawn_drop_particle(&((Moby *)m)->pos, v, random_integer_below(2), ticks);
    }
    for (i = 0; i < rings; i++) {
        Particle *ring;
        random_vector(v, 1.0f, 1.0f);
        FastVecAdd(v, v, &((Moby *)m)->pos);
        v[2] = *surface + 0.05f;
        ring = spawn_splash_particle(v, pokitaru_zero_vec, surface, random_float_between(3.0f, 6.0f),
                                     i == 0 ? 1.0f : -1.0f);
        if (ring != 0) {
            ring->draw_range = truncate_float_to_s32(4.0f) + 64;
            ring->timer = truncate_float_to_s32(scale_frames(random_float_between(30.0f, 90.0f)));
            ring->color = FastTweenColor(tanker_drop_ring_color_a_gp, tanker_drop_ring_color_b_gp,
                                         random_float_between(0.0f, 1.0f));
        }
    }
}

/* The sparks behind a falling drop: speeds per second, sizes, colours and the three times of a particle of type 2 */
extern float tanker_drop_spark_spread_speed_gp SDATA(tanker_drop_spark_spread_speed_gp);
extern float tanker_drop_spark_rise_speed_min_gp SDATA(tanker_drop_spark_rise_speed_min_gp);
extern float tanker_drop_spark_rise_speed_max_gp SDATA(tanker_drop_spark_rise_speed_max_gp);
extern float tanker_drop_spark_start_size_gp SDATA(tanker_drop_spark_start_size_gp);
extern float tanker_drop_spark_end_size_gp SDATA(tanker_drop_spark_end_size_gp);
extern int tanker_drop_spark_start_color_a_gp SDATA(tanker_drop_spark_start_color_a_gp);
extern int tanker_drop_spark_start_color_b_gp SDATA(tanker_drop_spark_start_color_b_gp);
extern int tanker_drop_spark_end_color_a_gp SDATA(tanker_drop_spark_end_color_a_gp);
extern int tanker_drop_spark_end_color_b_gp SDATA(tanker_drop_spark_end_color_b_gp);
extern int tanker_drop_spark_in_ticks_gp SDATA(tanker_drop_spark_in_ticks_gp);
extern int tanker_drop_spark_mid_ticks_gp SDATA(tanker_drop_spark_mid_ticks_gp);
extern int tanker_drop_spark_out_ticks_gp SDATA(tanker_drop_spark_out_ticks_gp);

/* A time that is up to a fifth shorter or longer */
#define ABOUT(ticks) \
    truncate_float_to_s32(scale_frames(random_float_between((float)(ticks) * 0.8f, (float)(ticks) * 1.2f)))

/* One spark: flies with the drop at first, then up. */
void spawn_tanker_drop_spark(char *m) {
    float velocity[4];
    float end_velocity[4];
    TankerDropVars *vars;
    int color, end_color, ticks1, ticks2, ticks3;
    vars = (TankerDropVars *)((Moby *)m)->pvars;
    random_vector(velocity, 0.0f, tanker_drop_spark_spread_speed_gp * g_frame_time);
    FastVecAdd(velocity, velocity, &vars->velocity);
    clear_vector(end_velocity);
    end_velocity[2] =
        random_float_between(tanker_drop_spark_rise_speed_min_gp, tanker_drop_spark_rise_speed_max_gp) * g_frame_time;
    velocity[3] = tanker_drop_spark_start_size_gp;
    end_velocity[3] = tanker_drop_spark_end_size_gp;
    color = FastTweenColor(tanker_drop_spark_start_color_a_gp, tanker_drop_spark_start_color_b_gp,
                           random_float_between(0.0f, 1.0f));
    end_color = FastTweenColor(tanker_drop_spark_end_color_a_gp, tanker_drop_spark_end_color_b_gp,
                               random_float_between(0.0f, 1.0f));
    ticks1 = ABOUT(tanker_drop_spark_in_ticks_gp);
    ticks2 = ABOUT(tanker_drop_spark_mid_ticks_gp);
    ticks3 = ABOUT(tanker_drop_spark_out_ticks_gp);
    PartType02Spawn(&((Moby *)m)->pos, velocity, end_velocity, color, end_color, ticks1, ticks2, ticks3, -1);
}

/* ---- Lamp of the resort, and strips of the green pool ---- */

enum LampState { LAMP_STARTS = 0, LAMP_WHOLE = 1, LAMP_BREAKS = 2 };

/* A lamp of the resort (MOBY_CLASS_LAMP_1859): a hit breaks it, which gives bolts, makes pieces and leaves the broken
   lamp (MOBY_CLASS_LAMP_DAMAGED_1860) in its place. */
void Pokitaru_BreakOnHitUpdate(char *m) {
    int broken = 0;
    struct HitMessage *hit = (struct HitMessage *)MobyGetHitMessage(m, HIT_FROM_MOBY, 0);
    switch (((Moby *)m)->state) {
        case LAMP_STARTS:
            ((Moby *)m)->state = LAMP_WHOLE;
            break;
        case LAMP_WHOLE:
            if (hit != 0 && hit->damage > 0.0f)
                broken = 1;
            if (broken)
                ((Moby *)m)->state = LAMP_BREAKS;
            break;
        case LAMP_BREAKS:
            Moby_PlaySound(0, 0, m);
            spawn_proximity_gated_bolts(m);
            spawn_moby_break_fragments(m, MOBY_CLASS_LAMP_PIECE_1861, 1, MOBY_CLASS_LAMP_PIECE_1861, 1, 11, 2);
            spawn_moby_from_placement(m, MOBY_CLASS_LAMP_DAMAGED_1860);
            DeleteMoby(m);
            break;
    }
}

/* The water of the pool that layered_render_batches.c draws: a mesh of four strips. Tables with one row
   for each strip: vertices, texture coordinates and colours */
extern int green_pool_scrolled_uvs[]; /* the moved texture coordinates */
extern int green_pool_uv_scroll[]; /* pairs: how far each picture has moved */
extern int green_pool_position_tables SDATA(green_pool_position_tables);
extern int green_pool_uv_tables SDATA(green_pool_uv_tables);

/* Draws the four strips with the texture that is set, moved by pair `scroll` of green_pool_uv_scroll. */
void emit_level11_layered_effect_batches_with_pair_offset(int scroll) {
    int *counts = (int *)&green_pool_mesh_vertex_counts;
    int *vertices = &green_pool_position_tables;
    int *uvs = &green_pool_uv_tables;
    int *colors = (int *)&green_pool_mesh_colors;
    int i;
    for (i = 0; i < 4; i++) {
        add_uv_scroll_offset(green_pool_scrolled_uvs, uvs[i], counts[i], (char *)green_pool_uv_scroll + scroll * 8);
        draw_env_overlay_mesh(counts[i], vertices[i], colors[i], green_pool_scrolled_uvs, 1);
    }
}
