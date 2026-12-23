/*
 * Novalis (level 1): what can be broken, the ship of the Blarg, the pools, the door, the plants and the help messages.
 *
 * About in the order of the file, with the class of each moby:
 *   a rock formation (704), a fan that swings (705) and three pieces of a bridge (709-711)
 *   the shot of the birdbots (722), and the explosion that all shots of the level make
 *   the wall of a cave (729), which only an explosion breaks
 *   the ship in which Agnogg lands (730, 731, 790), which leads through three scenes and ends the mission "Find a new
 *   ship", and the bridge that comes down after it (746)
 *   the pools with waves (751) and the drops that fall into them (787)
 *   green mushroom (754), its underside (1042) and tall shroom (1813)
 *   two sets of scrolling water layers: rippling (761) and pulsing (1225)
 *   the halves of a sliding door (768, 769), a pipe (778) and the same pipe broken, with smoke (779)
 *   beehive (815), which can bring back enemies
 *   the help messages (1341), burning pieces (1510), the effects of the cutscenes (1546) and glass that mirrors the
 *   world (1848)
 *
 * The game calls each *_update function once per frame for each moby of its class. The birdbots and the ships are in
 * elevator_and_birdbot.c. docs/game/novalis.md tells how it all fits together.
 *
 * In this file, in order:
 *   Rock formation (704): rock_formation_update
 *   Fan (705): fan_update
 *   Pieces of a bridge (709, 710, 711): bridge_piece_update
 *   Shot of the birdbots (722): spawn_birdbot_projectile
 *   Wall of a cave (729): destroyable_cave_wall_update
 *   Ship of the Blarg (730, 731, 790): apply_cutscene_big_head_cheat
 *   Bridge (746): bridge_half_update
 *   Pools (751): pool_tiles_and_effects_update
 *   Green mushroom (754): green_mushroom_update
 *   Rippling water layers (761): draw_rippling_scroll_layers
 *   Sliding door (768, 769): sliding_door_half_update_l01
 *   Pipe (778) and broken pipe (779): pipe_update_l01
 *   Drop from a ceiling (787): pool_drip
 *   Beehive (815): beehive_update
 *   Underside of the green mushroom (1042): mushroom_underside_update
 *   Pulsing water layers (1225): draw_pulsing_scroll_layers
 *   Help messages (1341): HelpHintDirectorUpdate
 *   Burning pieces (1510): burning_piece_update
 *   Effects of the cutscenes (1546): level01_cutscene_effects_update
 *   Tall shroom (1813): tall_shroom_update
 *   Glass that mirrors the world (1848): generate_level01_environment_map_uvs
 */
#include "common.h"
#include "enums/text_id.h"
#include "structs/hit_message.h"
#include "include_asm.h"
#include "structs/hero.h"
#include "structs/moby.h"
#include "structs/vector.h"
#include "game/render/draw.h"
#include "overlays/shared/draw_lists.h"
#include "overlays/shared/effect_particle_updates.h"
#include "overlays/shared/frame_counts.h"
#include "overlays/shared/moby_ground_collision.h"
#include "overlays/shared/moby_path_and_manipulators.h"
#include "overlays/shared/move_control_and_clear_path.h"
#include "asm_functions/shared_levels.h"
#include "game/math/fastfunc.h"
#include "game/moby/mobyutil.h"
#include "overlays/shared/ripple_patches.h"
#include "overlays/shared/sound_playback.h"
#include "enums/moby_class.h"
#include "enums/hero_state.h"
#include "asm_functions/executable.h"
#include "game/moby/mobyfunc.h"
#include "overlays/shared/hero_idle_and_animation.h"
#include "game/audio/sound.h"
#include "overlays/shared/moby_frame_packet.h"
#include "game/render/vuchain.h"
#include "overlays/shared/bolts_and_wrench.h"
#include "overlays/shared/nanotech_ball_and_suck_cannon.h"
#include "game/system/memcard.h"
#include "overlays/shared/mine_bomb_and_debris.h"
#include "overlays/shared/crates_and_veldin_ship.h"
#include "overlays/shared/twin_names.h"
#include "overlays/shared/water_pool_and_sand_mouse.h"
#include "overlays/shared/gold_bolts_and_teleporters.h"
#include "asm_functions/level_01.h"
#include "game/system/space.h"
#include "overlays/shared/moby_context_table.h"
#include "overlays/l01_novalis/spark_particles.h"
#include "overlays/shared/tracked_moby_show.h"
#include "overlays/shared/cutscene_and_movie_playback.h"
#include "overlays/shared/pause_menu.h"
#include "overlays/shared/ship_mode_and_level_entry.h"
#include "overlays/shared/moby_drops_and_death.h"
#include "core/libc/printf_rand.h"
#include "enums/cheat.h"
#include "structs/gs_packet.h"
#include "structs/moby_anim.h"
#include "structs/records.h"
#include "structs/checkpoint.h"
#include "structs/flash_light.h"
#include "structs/hit_response.h"
#include "structs/manipulator.h"
#include "structs/cutscene.h"
#include "structs/cuboid.h"
#include "structs/voice.h"
#include "structs/water_pool.h"
#include "structs/knockback.h"
#include "structs/usage_stats.h"
#include "structs/help.h"
#include "structs/collision.h"
#include "structs/particle.h"
#include "structs/water_look.h"
#include "pvars/amoeboid.h"
#include "pvars/camera_trigger.h"
#include "enums/game_mode.h"
#include "enums/ground_type.h"
#include "enums/level.h"
#include "pvars/novalis.h"
#include "enums/help_record.h"

extern char gSpecialItems[];
extern Hero g_hero;
extern char novalis_camera_pos[];
extern f32 g_frame_time MACRO_ADDR;
extern s32 g_current_level_index MACRO_ADDR;
extern unsigned char help_stats_base[]; /* for VIA_BASE */
extern unsigned char hero_globals_base[]; /* for VIA_BASE */
extern s32 novalis_game_mode MACRO_ADDR; /* enum GameMode */

#define BLAST_ONLY (HIT_FROM_BLAST & ~HIT_FROM_MOBY) /* for MobyGetHitMessage: explosions, not the wrench */

/* ---- Rock formation (704) ---- */

/* Three classes of rock pieces (696-698); each piece gets one of them at random. */
typedef struct PieceClasses {
    u32 oclass[3];
} PieceClasses;

extern PieceClasses l01_rock_formation_debris_oclass_choices;

/* KEPT: the arguments in another order, no result. */
extern void spawn_debris_moby_v(void *, void *, u32, s32, f32, f32, f32, f32, s32) __asm__("func_L01_002F9908");

/* Three rocks that stand in the way. Any hit with damage breaks one for good: 200 puffs of dust and 40 pieces fly out
   of it. */
void rock_formation_update(Moby *moby) {
    HitMessage *hit;
    int i;
    int piece;
    float size;

    hit = (HitMessage *)MobyGetHitMessage(moby, HIT_FROM_MOBY, 0);
    moby->hit_slot = MOBY_NO_HIT; /* no hit */
    if (hit != 0 && hit->damage > 0.0f) {
        Moby_PlaySound(0, 16, moby);
        for (i = 0; i < 200; i++) {
            {
                Vec4 vel;
                Vec4 pos;
                Vec4 off;

                pos.q = 0;
                pos.f[0] = random_float_between(-1.0f, 1.0f);
                pos.f[1] = random_float_between(-1.0f, 1.0f);
                pos.f[2] = random_float_between(-1.0f, 1.0f);
                off.q = 0;
                vel.q = pos.q;
                /* BUG: scaling the sides does not turn the box, so the dust does not start where the rock was. */
                size = random_float_between(-1.0f, 1.0f);
                size *= FastCos(moby->rot.z);
                off.f[0] = size;
                size = random_float_between(-0.3f, 0.3f);
                size *= FastSin(moby->rot.z);
                off.f[1] = size;
                off.f[2] = random_float_between(0.0f, 2.0f);
                pos.q = off.q;
                FastVecAdd(&pos, &pos, &moby->pos);
                vec_scale_to_length(&vel, &vel, random_float_between(0.5f, 1.5f) * g_frame_time);
                size = random_float_between(0.5f, 1.0f) * 210000.0f;
                spawn_growing_particle(&pos, &vel, 0x5F787878, 0x181818, size, scale_ticks(random_int_between(30, 90)));
            }
        }
        for (piece = 0; piece < 40; piece++) {
            PieceClasses classes;
            Vec4 vel;
            Vec4 pos;
            Vec4 off;

            classes = l01_rock_formation_debris_oclass_choices;
            pos.q = 0;
            pos.f[0] = random_float_between(-1.0f, 1.0f);
            pos.f[1] = random_float_between(-1.0f, 1.0f);
            pos.f[2] = random_float_between(-1.0f, 1.0f);
            off.q = 0;
            vel.q = pos.q;
            size = random_float_between(-1.2f, 1.2f);
            size *= FastCos(moby->rot.z);
            off.f[0] = size;
            size = random_float_between(-0.4f, 0.4f);
            size *= FastSin(moby->rot.z);
            off.f[1] = size;
            off.f[2] = random_float_between(0.5f, 2.0f);
            pos.q = off.q;
            FastVecAdd(&pos, &pos, &moby->pos);
            vec_scale_to_length(&vel, &vel, random_float_between(1.0f, 5.0f) * g_frame_time);
            ((void (*)(void *, void *, int, float, int, float, float, float, int))spawn_debris_moby_v)(
                &pos, &vel, classes.oclass[random_integer_below(3)], random_float_between(0.04f, 0.09f),
                random_int_between(60, 180), 1.0f, 1.0f, 0.75f, 0);
        }
        SetDeathBits(moby, 0, -1);
        DeleteMoby(moby);
    }
}

/* ---- Fan (705) ---- */

enum FanState { FAN_STARTS = 0, FAN_SWINGS = 1 };

typedef struct FanVars {
    f32 speed; /* 0x00 part of its top speed, -1 to 1 */
    f32 wanted_speed; /* 0x04 1 or -1 */
    s32 timer; /* 0x08 frames until it goes the other way */
} FanVars;

/* Five fans that turn one way for a second and a half, up to two turns per second, and then the other way. What is
   within 1.2 of one gets hit.
   Adapted from Lombyte's project (GPL-3.0) for PAL: overlays/l01/unclassified_002f9810.c, FUN_L01_002f9bf0. */
void fan_update(Moby *moby) {
    FanVars *vars;
    HitInfo hit;

    vars = (FanVars *)moby->pvars;
    if (moby->state == FAN_STARTS) {
        copy_hero_light(moby);
        moby->state = FAN_SWINGS;
        vars->speed = random_float_between(-1.0f, 1.0f);
        vars->wanted_speed = (rand() & 1) ? 1.0f : -1.0f;
    }
    hit.source = moby;
    hit.flags = HIT_FROM_MOBY | HIT_HURTS_HERO;
    hit.damage = 0;
    clear_vector(&hit);
    hit.has_push = 0;
    coll_sphere_mobys(&moby->pos, 1.2f, COLL_BOTH_SIDES, moby, &hit);
    if (vars->wanted_speed == vars->speed) {
        if (fast_dec_timer(&vars->timer)) {
            vars->wanted_speed = -vars->wanted_speed;
            vars->timer = scale_ticks(90);
        }
    }
    vars->speed += g_frame_time * 4.0f * vars->wanted_speed;
    if (vars->speed > 1.0f) {
        vars->speed = 1.0f;
    }
    if (vars->speed < -1.0f) {
        vars->speed = -1.0f;
    }
    moby->rot.z = FastAddRots(moby->rot.z, g_frame_time * -DEG(720) * vars->speed);
}

/* ---- Pieces of a bridge (709, 710, 711) ---- */

extern s32 level_moby_killed[][64];
extern s32 novalis_moby_killed[];
extern LevelState novalis_checkpoint_level_state;
extern PieceClasses l01_bridge_piece_debris_oclass_choices;

/* The bit of a moby in level_moby_killed (for the save file) and in novalis_moby_killed (for this visit). */
#define KILLED_BIT(moby) (1 << ((moby)->save_id & 0x1F))

/* A piece of the bridge that the jet (688) shoots down. Only an explosive shot (686) breaks it, into 20 pieces, and it
   stays broken.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l01/unclassified_002f9810.c, FUN_L01_002f9d80. */
void bridge_piece_update(Moby *moby) {
    HitMessage *hit;
    PieceClasses classes;
    Vec4 vel;
    Vec4 pos;
    f32 distance;
    f32 angle;
    s32 i;

    hit = MobyGetHitMessage(moby, HIT_FROM_HERO, 0);
    if (novalis_checkpoint_level_state.collected[(s16)moby->save_id] != 0 ||
        (level_moby_killed[g_current_level_index][(s16)moby->save_id >> 5] >> ((s16)moby->save_id & 0x1F)) & 1) {
        DeleteMoby(moby);
    }
    if (hit != 0 && ((Moby *)hit->source)->oclass == MOBY_CLASS_EXPLOSIVE_SHOT) {
        for (i = 0; i < 20; i++) {
            classes = l01_bridge_piece_debris_oclass_choices;
            pos.q = 0;
            pos.f[0] = random_float_between(-g_frame_time, g_frame_time);
            pos.f[1] = random_float_between(-g_frame_time, g_frame_time);
            pos.f[2] = random_float_between(-g_frame_time, g_frame_time);
            vel.q = pos.q;
            distance = random_float_between(2.0f, 3.0f);
            angle = random_angle_radians();
            pos.f[0] = FastCos(angle) * distance;
            pos.f[1] = FastSin(angle) * distance;
            pos.f[2] = 0.0f;
            vec_scale_to_length(&vel, &vel, random_float_between(g_frame_time * 5.0f, g_frame_time * 20.0f));
            FastVecAdd(&pos, &pos, &moby->pos);
            spawn_debris_moby_v(&pos, &vel, classes.oclass[random_integer_below(3)], random_int_between(180, 300),
                                0.05f, 1.0f, 1.0f, 0.75f, 0);
        }
        level_moby_killed[g_current_level_index][(s16)moby->save_id >> 5] |= 1 << ((s16)moby->save_id & 0x1F);
        novalis_moby_killed[(s16)moby->save_id >> 5] |= 1 << ((s16)moby->save_id & 0x1F);
        DeleteMoby(moby);
    } else {
        moby->hit_slot = MOBY_NO_HIT; /* no hit */
    }
}

/* ---- Shot of the birdbots (722) ---- */

typedef struct BirdbotShotVars {
    Vec4 velocity; /* 0x00 per frame */
    struct Moby *owner; /* 0x10 it does not hit this one */
    s32 timer; /* 0x14 frames left */
} BirdbotShotVars;

/* A birdbot shoots: a small shot from pos, with a red and an orange light on it. yaw and pitch are not used.
   Returns 0 when there is no free moby.
   Adapted from Lombyte's project (GPL-3.0) for PAL: src/overlays/l01/unclassified_002f9810.c, FUN_L01_002fa068. */
char *spawn_birdbot_projectile(Moby *owner, void *pos, void *velocity, float yaw, float pitch, int life) {
    Vec4 start;
    Vec4 step;
    Moby *shot;
    BirdbotShotVars *vars;
    Vec4 *start_ptr;
    Vec4 *step_ptr;

    start_ptr = &start;
    step_ptr = &step;
    start = *(Vec4 *)pos;
    step = *(Vec4 *)velocity;
    shot = CreateMoby(MOBY_CLASS_BIRDBOT_SHOT);
    if (shot != 0) {
        vars = (BirdbotShotVars *)shot->pvars;
        vars->owner = owner;
        shot->update_dist = 127;
        shot->draw_dist = 127;
        shot->visible = 1;
        shot->scale = shot->scale * 0.5f;
        set_moby_color(shot, 127, 127, 127);
        shot->rot.x = random_angle_radians();
        shot->rot.y = random_angle_radians();
        shot->rot.z = random_angle_radians();
        qcopy(&shot->pos, start_ptr);
        qcopy(&vars->velocity, step_ptr);
        vars->timer = life;
        spawn_glow_on_moby_particle(210000.0f, shot, 0x2F00007F, life, -1);
        spawn_glow_on_moby_particle(115500.0f, shot, 0x4F004F7F, vars->timer, -1);
        moby_build_matrix(shot);
    }
    return shot;
}

/* Six colours, of which each particle of an explosion gets one. */
typedef struct FireColors {
    u32 color[6];
} FireColors;

extern FireColors novalis_explosion_inner_colors;
extern FireColors novalis_explosion_outer_colors;
extern FlashLight novalis_explosion_light;

/* An explosion without damage: three parts with fire and smoke, a pink and a purple ball of light, a sound (-1: none)
   and a light (0: none, below 0: of normal size). A moby that is already deleted makes no sound; without a moby there
   are no balls of light either.
   Adapted from Lombyte's project (GPL-3.0) for PAL: overlays/l01/gameplay/entities/002f9810.c, FUN_L01_002fa1b0. */
void spawn_explosion_effects(void *owner, void *where, s32 sound, f32 scale, f32 light) {
    Moby *moby = owner;
    Vec4 pos;
    Vec4 velocity;
    FireColors inner;
    FireColors outer;
    FireColors *inner_ptr;
    Vec4 *pos_ptr;
    f32 size;
    f32 speed;
    s32 i;

    /* KEPT: pos and inner have to be used through pointers. */
    pos_ptr = &pos;
    pos = *(Vec4 *)where;
    clear_vector(&velocity);
    inner_ptr = &inner;
    for (i = 2; i >= 0; i--) {
        speed = random_float_between(8.0f, 10.0f) * g_frame_time;
        size = scale * 400000.0f;
        inner = novalis_explosion_inner_colors;
        outer = novalis_explosion_outer_colors;
        spawn_fire_particle(pos_ptr, &velocity, inner_ptr->color[random_integer_below(6)],
                            outer.color[random_integer_below(6)], size,
                            random_int_between(scale_ticks(15), scale_ticks(20)),
                            random_int_between(scale_ticks(25), scale_ticks(30)), 0, 0, speed * scale);
    }

    if (moby != 0) {
        spawn_glow_particle(moby, pos_ptr, &velocity, scale + scale, scale_ticks(20), 127, 0, 64, 48);
        spawn_glow_particle(moby, pos_ptr, &velocity, scale * 1.5f, scale_ticks(29), 32, 0, 32, 0);
        if (moby->state != MOBY_FREE) {
            if (moby->state != MOBY_DELETED && sound != -1) {
                Moby_PlaySound(sound, 0, moby);
            }
        }
    }

    if (light != 0.0f) {
        if (light > 0.0f) {
            novalis_explosion_light.radius_max = light;
            novalis_explosion_light.radius_min = light;
            novalis_explosion_light.radius_start = light;
        } else {
            novalis_explosion_light.radius_max = 13.0f;
            novalis_explosion_light.radius_min = 13.0f;
            novalis_explosion_light.radius_start = 13.0f;
        }
        spawn_flash_light(&novalis_explosion_light, pos_ptr, 0, 0);
    }
}

extern Vec4 novalis_coll_hit_point;

/* The shot flies, and falls a little faster each frame, until its time is over or it hits something: 1 damage and a
   small explosion. It also disappears at 64 from the camera.
   Adapted from Lombyte's project (GPL-3.0) for PAL: overlays/l01/unclassified_002f9810.c, FUN_L01_002fa4c0. */
void birdbot_projectile_update(Moby *moby) {
    BirdbotShotVars *vars;
    Vec4 *pos;
    Vec4 prev;
    HitInfo hit;
    Vec4 explosion_pos;
    float ticks_10;
    float ticks_100;
    float zero;
    float one;
    float ten;
    float half;

    vars = (BirdbotShotVars *)moby->pvars;
    pos = (Vec4 *)&moby->pos;
    qcopy(&prev, pos);
    zero = 0.0f;
    one = 1.0f;
    ten = 10.0f;
    ticks_10 = scale_frames(ten);
    ticks_100 = scale_frames(ten);
    ticks_100 = ticks_100 * scale_frames(ten);
    vars->velocity.f[2] -= (ticks_10 * zero + one) * 2.0f / ticks_100;
    FastVecAdd(pos, pos, &vars->velocity);
    if (moby->pos.x < zero || moby->pos.y < zero || moby->pos.z < zero ||
        vec_distance_xy(pos, novalis_camera_pos) > 64.0f) {
        DeleteMoby(moby);
        return;
    }
    hit.source = moby;
    hit.flags = HIT_FROM_MOBY | HIT_HURTS_HERO;
    hit.damage = one;
    hit.has_push = 1;
    qcopy(&hit.push, &vars->velocity);
    hit.push.f[2] = one;
    hit.push.f[3] = HIT_PUSH_MARK;
    hit.kind = HIT_KIND_SHOT;
    hit.strength = 1;
    hit.source_class = moby->oclass;
    if (fast_dec_timer(&vars->timer) != 0) {
        explosion_pos = *(Vec4 *)&moby->pos;
        spawn_explosion_effects(moby, &explosion_pos, 0, 0.5f, zero);
        DeleteMoby(moby);
    } else if (coll_line(&prev, pos, 0, vars->owner, &hit) != 0) {
        qcopy(pos, &novalis_coll_hit_point);
        explosion_pos = *(Vec4 *)&moby->pos;
        spawn_explosion_effects(moby, &explosion_pos, 0, 0.5f, zero);
        DeleteMoby(moby);
    } else {
        half = 0.5f;
        if (coll_sphere_mobys(pos, half, COLL_BOTH_SIDES, vars->owner, &hit) != 0) {
            explosion_pos = *(Vec4 *)&moby->pos;
            spawn_explosion_effects(moby, &explosion_pos, 0, half, zero);
            DeleteMoby(moby);
        }
    }
}

/* ---- Wall of a cave (729) ---- */

extern PieceClasses l01_cave_wall_debris_oclass_choices;

/* KEPT: the same function as spawn_debris_moby, with the arguments in another order. */
extern void spawn_debris_moby_r(void *, void *, unsigned int, float, int, float, float, float,
                                int) __asm__("func_L01_002F9908");

/* The wall that hides a cave. An explosion breaks it for good into 500 puffs of dust and 100 pieces of rock, and sets
   SPECIAL_ITEM_NOVALIS_CAVE_OPEN: what looks at that is not known. */
void destroyable_cave_wall_update(char *moby) {
    struct Moby *wall = (struct Moby *)moby;
    Vec4 dust_vel_or_classes;
    Vec4 a;
    Vec4 b;
    Vec4 c;
    unsigned char *items;
    int *oclass;
    float amount, offset_x_or_size, offset_y;
    int puff;
    int piece;
    int pick_or_life;
    unsigned short save_id;
    short id;

    save_id = wall->save_id;
    id = save_id;
    if (novalis_checkpoint_level_state.collected[id] != 0) {
        DeleteMoby(wall);
        return;
    }
    if ((*(int *)(VIA_BASE(level_moby_killed) + ((id >> 5) * 4 + (g_current_level_index << 8))) >> (save_id & 0x1F)) &
        1) {
        DeleteMoby(wall);
        return;
    }
    if (MobyGetHitMessage(wall, BLAST_ONLY, 0) == 0) {
        return;
    }
    Moby_PlaySound(0, 0, wall);
    for (puff = 0; puff < 500; puff++) {
        a.q = 0;
        a.f[0] = random_float_between(-1.0f, 1.0f);
        a.f[1] = random_float_between(-1.0f, 1.0f);
        a.f[2] = random_float_between(-1.0f, 1.0f);
        dust_vel_or_classes.q = a.q;
        b.q = 0;
        /* BUG: scaling the sides does not turn the box with the wall. */
        offset_x_or_size = random_float_between(-4.0f, 4.0f);
        offset_x_or_size = offset_x_or_size * FastCos(wall->rot.z);
        b.f[0] = offset_x_or_size;
        offset_y = random_float_between(-1.0f, 1.0f);
        offset_y = offset_y * FastSin(wall->rot.z);
        b.f[1] = offset_y;
        b.f[2] = random_float_between(0.0f, 8.0f);
        a.q = b.q;
        FastVecAdd(&a, &a, &wall->pos);
        amount = random_float_between(1.5f, 3.5f);
        vec_scale_to_length(&dust_vel_or_classes, &dust_vel_or_classes, amount * g_frame_time);
        amount = random_float_between(1.5f, 3.5f);
        offset_x_or_size = amount * 210000.0f;
        pick_or_life = random_int_between(120, 240);
        spawn_growing_particle(&a, &dust_vel_or_classes, 0x5F787878, 0x181818, offset_x_or_size,
                               scale_ticks(pick_or_life));
    }

    for (piece = 0; piece < 100; piece++) {
        /* KEPT: the same variable is the velocity of the dust and then the classes of the pieces. */
        *(PieceClasses *)&dust_vel_or_classes = l01_cave_wall_debris_oclass_choices;
        b.q = 0;
        b.f[0] = random_float_between(-1.0f, 1.0f);
        b.f[1] = random_float_between(-1.0f, 1.0f);
        b.f[2] = random_float_between(-1.0f, 1.0f);
        c.q = 0;
        a.q = b.q;
        offset_x_or_size = random_float_between(-4.0f, 4.0f);
        offset_x_or_size = offset_x_or_size * FastCos(wall->rot.z);
        c.f[0] = offset_x_or_size;
        offset_y = random_float_between(-1.0f, 1.0f);
        offset_y = offset_y * FastSin(wall->rot.z);
        c.f[1] = offset_y;
        c.f[2] = random_float_between(1.0f, 8.0f);
        b.q = c.q;
        FastVecAdd(&b, &b, &wall->pos);
        amount = random_float_between(1.0f, 5.0f);
        vec_scale_to_length(&a, &a, amount * g_frame_time);
        pick_or_life = random_integer_below(3);
        oclass = &dust_vel_or_classes.i[pick_or_life];
        amount = random_float_between(0.05f, 0.15f);
        pick_or_life = random_int_between(60, 180);
        spawn_debris_moby_r(&b, &a, *oclass, amount, pick_or_life, 1.0f, 1.0f, 0.75f, 0);
    }

    *(int *)(VIA_BASE(level_moby_killed) + ((((short)wall->save_id) >> 5) * 4 + (g_current_level_index << 8))) |=
        KILLED_BIT(wall);
    novalis_moby_killed[((short)wall->save_id) >> 5] |= KILLED_BIT(wall);
    items = gSpecialItems;
    items[14] = 1; /* SPECIAL_ITEM_NOVALIS_CAVE_OPEN */
    DeleteMoby(wall);
}

/* ---- Ship of the Blarg (730, 731, 790) ---- */

extern unsigned char gCheats[] MACRO_ADDR;
extern CutsceneState novalis_cutscene_state;
extern Manip novalis_big_head_manipulator;

/* With the cheat for big heads the mayor of Novalis has one in the scenes too: 2.75 times its size. */
void apply_cutscene_big_head_cheat(void) {
    if (novalis_game_mode == GAME_MODE_CUTSCENE && gCheats[CHEAT_BIG_HEAD_NPCS] != 0) {
        int i;
        for (i = 0; i < novalis_cutscene_state.moby_count; i++) {
            Moby *moby = novalis_cutscene_state.mobys[i];
            if (moby->oclass == MOBY_CLASS_MAYOR_NOVALIS) {
                Manip *manip = &novalis_big_head_manipulator;
                if (manip->attached == 0) {
                    AttachManipulator(moby, 0, manip);
                    manip->scale.f[0] = 2.75f;
                    manip->scale.f[1] = 2.75f;
                    manip->scale.f[2] = 2.75f;
                }
            }
        }
    }
}

/* Moby.state of the ship. The front (730) goes from TOUCHES_DOWN to STANDS, without the scenes. */
enum AgnoggShipState {
    SHIP_STARTS = 0,
    SHIP_HIDES = 1, /* until the hero is in its cuboid */
    SHIP_LANDS = 2,
    SHIP_TOUCHES_DOWN = 3, /* to the end of its animation */
    SHIP_WAITS_FOR_GUARDS = 4, /* until three birdbots are gone and the hero is well */
    SHIP_WAITS_FOR_SCENE = 5, /* three quarters of a second */
    SHIP_SCENE_BEFORE_MOVIE = 6,
    SHIP_SCENE_AFTER_MOVIE = 7,
    SHIP_ENDS_MISSION = 8,
    SHIP_STANDS = 10
};

/* Moby.seq of the ship */
enum AgnoggShipAnim { SHIP_ANIM_FLIES = 0, SHIP_ANIM_TOUCHES_DOWN = 1, SHIP_ANIM_STANDS = 2 };

typedef struct AgnoggShipVars {
    f32 start_height; /* 0x00 above the place where it lands */
    s32 camera_trigger; /* 0x04 number of the moby that shows the landing, -1 none */
    s16 timer; /* 0x08 */
    s16 old_draw_dist; /* 0x0A only written */
    f32 land_z; /* 0x0C */
    s32 cuboid; /* 0x10 it comes down when the hero is in it */
    s32 guards[3]; /* 0x14 numbers of the birdbots, -1 none */
    s32 other_camera_trigger; /* 0x20 number of another camera trigger, -1 none; not read here */
    u8 pad_24[4];
    s32 unk_28; /* 0x28 -1 in the level; nothing reads it */
    s32 unk_2C; /* 0x2C 57 or -1 in the level; nothing reads it */
    s32 checkpoint; /* 0x30 cuboid: the hero comes back there after the scenes */
    s32 bridge_halves[2]; /* 0x34 numbers of the mobys, -1 none */
    s32 bridge_camera_trigger; /* 0x3C number of the moby that shows the bridge */
} AgnoggShipVars;

extern Moby *novalis_mobys MACRO_ADDR;
extern LevelCuboid *novalis_cuboids MACRO_ADDR; /* the boxes of the level, not only for cameras */
extern LevelState novalis_current_level_state;
extern unsigned char novalis_mission_state_at_load[] MACRO_ADDR;
extern char novalis_current_moby_states[];

#define MISSION_STATE(mission) (VIA_BASE(saved_mission_state))[(mission) + (g_current_level_index << 4)]

#define BRIDGE_COMES_DOWN 2 /* Moby.command of a half of the bridge */

/* The ship with which Agnogg comes: the front (730) and the part that leads (790) both run this. It lands while a
   camera looks at it. When its three birdbots are gone, the part that leads starts scene 3, movie 3 and scene 4, opens
   Kerwan on the map, lets the bridge down, ends the mission and saves the game. */
void agnogg_ship_update(Moby *moby) {
    AgnoggShipVars *vars;
    CameraTriggerVars *trigger;
    int mission_state;
    int count;
    int guards_gone;
    int i;
    int hero_mode;
    float land_z;
    float start_height;

    vars = (AgnoggShipVars *)moby->pvars;
    apply_cutscene_big_head_cheat();
    FastDecTimer(&vars->timer);
    switch (moby->state) {
        case SHIP_STARTS:
            land_z = moby->pos.z - 0.75f;
            moby->update_dist = 255;
            moby->state = SHIP_HIDES;
            vars->timer = 0;
            start_height = vars->start_height;
            vars->land_z = land_z;
            moby->collision = 0;
            moby->flags = moby->flags | (MOBY_HIDDEN | MOBY_NO_ANIM);
            moby->pos.z = moby->pos.z + start_height;
            break;
        case SHIP_HIDES:
            mission_state =
                *(unsigned char *)(moby->mission + (g_current_level_index << 4) + VIA_BASE(saved_mission_state));
            if (mission_state == MISSION_DONE) {
                if (moby->next_seq != SHIP_ANIM_STANDS) {
                    MobyBlendAnimation(moby, SHIP_ANIM_STANDS, 0, scale_ticks(20));
                }
                moby->state = SHIP_STANDS;
                moby->flags = moby->flags & ~(MOBY_HIDDEN | MOBY_NO_ANIM);
                moby->draw_dist = mission_state; /* MISSION_DONE is 255, the farthest */
                moby->collision = moby->pclass->collision;
            } else {
                if (novalis_game_mode == GAME_MODE_PLAY) {
                    unsigned char *items = gSpecialItems;
                    if (items[15] == 0) {
                        start_scene(5);
                        items[15] = 1; /* the first scene was shown */
                    }
                }
                hide_hero_ship(); /* until show_hero_ship below */
                if (is_point_in_cuboid(&((Hero *)VIA_BASE(g_hero))->motion.pos, vars->cuboid) != 0) {
                    moby->flags = moby->flags & ~(MOBY_HIDDEN | MOBY_NO_ANIM);
                    moby->collision = moby->pclass->collision;
                    if (vars->camera_trigger != -1) {
                        trigger = (void *)novalis_mobys[vars->camera_trigger].pvars;
                        trigger->duration = scale_ticks(420);
                        novalis_mobys[vars->camera_trigger].command = CAMERA_TRIGGER_STARTS;
                        clear_vector(&novalis_cuboids[trigger->camera_cuboid].rot);
                        clear_vector(&trigger->camera_rot);
                        novalis_cuboids[trigger->camera_cuboid].rot.f[1] =
                            -fast_atan2(vec_distance_xy(&novalis_cuboids[trigger->camera_cuboid].pos, &moby->pos),
                                        moby->pos.z - novalis_cuboids[trigger->camera_cuboid].pos.f[2]);
                        novalis_cuboids[trigger->camera_cuboid].rot.f[2] =
                            fast_atan2(moby->pos.x - novalis_cuboids[trigger->camera_cuboid].pos.f[0],
                                       moby->pos.y - novalis_cuboids[trigger->camera_cuboid].pos.f[1]);
                    }
                    moby->state = SHIP_LANDS;
                }
            }
            break;
        case SHIP_LANDS:
            moby->pos.z = moby->pos.z - g_frame_time * 5.0f;
            if (vars->camera_trigger != -1) {
                trigger = (void *)novalis_mobys[vars->camera_trigger].pvars;
                trigger->camera_rot.f[1] =
                    -fast_atan2(vec_distance_xy(&novalis_cuboids[trigger->camera_cuboid].pos, &moby->pos),
                                moby->pos.z - novalis_cuboids[trigger->camera_cuboid].pos.f[2]);
                trigger->camera_rot.f[2] = fast_atan2(moby->pos.x - novalis_cuboids[trigger->camera_cuboid].pos.f[0],
                                                      moby->pos.y - novalis_cuboids[trigger->camera_cuboid].pos.f[1]);
            }
            if (moby->next_seq == SHIP_ANIM_FLIES) {
                if (moby->pos.z - vars->land_z <= 0.0f) {
                    MobySetAnimation(moby, SHIP_ANIM_TOUCHES_DOWN, 0);
                }
            }
            if (moby->pos.z <= vars->land_z) {
                moby->pos.z = vars->land_z;
                moby->state = SHIP_TOUCHES_DOWN;
            }
            break;
        case SHIP_TOUCHES_DOWN:
            if (moby->seq != SHIP_ANIM_TOUCHES_DOWN) {
                break;
            }
            if ((moby->anim_flags & MOBY_ANIM_LOOPED) == 0) {
                break;
            }
            if (moby->next_seq != SHIP_ANIM_STANDS) {
                MobyBlendAnimation(moby, SHIP_ANIM_STANDS, 0, scale_ticks(20));
            }
            if (moby->oclass == MOBY_CLASS_AGNOGG_SHIP_FRONT) {
                moby->state = SHIP_STANDS;
            } else {
                moby->state = SHIP_WAITS_FOR_GUARDS;
            }
            break;
        case SHIP_WAITS_FOR_GUARDS:
            guards_gone = 1;
            count = 0;
            i = 0;
            do {
                if (vars->guards[i] != -1 && (char *)novalis_mobys + (vars->guards[i] << 8) != 0 &&
                    ((Moby *)((char *)novalis_mobys + (vars->guards[i] << 8)))->state != MOBY_FREE &&
                    ((Moby *)((char *)novalis_mobys + (vars->guards[i] << 8)))->state != MOBY_DELETED) {
                    guards_gone = 0;
                    break;
                }
                count++;
                i++;
            } while (count < 3);
            if (guards_gone == 0) {
                break;
            }
            hero_mode = ((Hero *)VIA_BASE(g_hero))->state.control_mode;
            if (hero_mode == HERO_MODE_HURT) {
                break;
            }
            if (hero_mode == HERO_MODE_DYING) {
                break;
            }
            vars->timer = scale_ticks(45);
            moby->state = SHIP_WAITS_FOR_SCENE;
            break;
        case SHIP_WAITS_FOR_SCENE:
            if (vars->timer != 0) {
                break;
            }
            vars->old_draw_dist = (*(unsigned short *)&moby->draw_dist);
            moby->flags = moby->flags | (MOBY_HIDDEN | MOBY_NO_ANIM);
            start_scene(3);
            moby->state = SHIP_SCENE_BEFORE_MOVIE;
            break;
        case SHIP_SCENE_BEFORE_MOVIE:
            if (novalis_game_mode == GAME_MODE_CUTSCENE) {
                break;
            }
            PlayMovieEntryIfIdle(3);
            moby->state = SHIP_SCENE_AFTER_MOVIE;
            break;
        case SHIP_SCENE_AFTER_MOVIE:
            if (novalis_game_mode == GAME_MODE_CUTSCENE) {
                break;
            }
            start_scene(4);
            moby->state = SHIP_ENDS_MISSION;
            break;
        case SHIP_ENDS_MISSION:
            if (novalis_game_mode == GAME_MODE_CUTSCENE) {
                break;
            }
            unlock_planet(LEVEL_KERWAN);
            queue_planet_unlock_message(LEVEL_KERWAN);
            moby->flags = moby->flags & ~(MOBY_HIDDEN | MOBY_NO_ANIM);
            /* The camera trigger counts as gone from now on, in the tables that SetDeathBits writes too. */
            if (vars->camera_trigger != -1) {
                novalis_current_level_state.collected[(*(short *)&novalis_mobys[vars->camera_trigger].save_id)] =
                    novalis_mobys[vars->camera_trigger].mission + 2;
                if (novalis_mobys[vars->camera_trigger].mission == MISSION_NONE ||
                    (novalis_mission_state_at_load[novalis_mobys[vars->camera_trigger].mission] != MISSION_DONE &&
                     MISSION_STATE(novalis_mobys[vars->camera_trigger].mission) == MISSION_DONE)) {
                    novalis_checkpoint_level_state.collected[(*(short *)&novalis_mobys[vars->camera_trigger].save_id)] =
                        novalis_mobys[vars->camera_trigger].mission + 2;
                }
            }
            if (vars->bridge_camera_trigger != -1) {
                trigger = (void *)novalis_mobys[vars->bridge_camera_trigger].pvars;
                trigger->duration = scale_ticks(180);
                novalis_mobys[vars->bridge_camera_trigger].command = CAMERA_TRIGGER_STARTS;
                if (vars->bridge_halves[0] != -1 && vars->bridge_halves[1] != -1) {
                    novalis_mobys[vars->bridge_halves[0]].command = BRIDGE_COMES_DOWN;
                    novalis_mobys[vars->bridge_halves[1]].command = BRIDGE_COMES_DOWN;
                    save_moby_bytes(&novalis_mobys[vars->bridge_halves[0]].command, 1,
                                    &novalis_mobys[vars->bridge_halves[0]], 1, novalis_current_moby_states);
                    save_moby_bytes(&novalis_mobys[vars->bridge_halves[1]].command, 1,
                                    &novalis_mobys[vars->bridge_halves[1]], 1, novalis_current_moby_states);
                }
            }
            mission_set_done(moby->mission);
            if (vars->checkpoint != -1) {
                set_checkpoint(&novalis_cuboids[vars->checkpoint].pos, &novalis_cuboids[vars->checkpoint].rot);
            }
            memcard_Save(0, -1);
            show_hero_ship();
            moby->state = SHIP_STANDS;
            break;
        case SHIP_STANDS:
            moby->pos.z = vars->land_z;
            break;
    }
}

/* ---- Bridge (746) ---- */

#define BRIDGE_LENGTH 11.0f /* from the hinge, which is below the place of the moby in the level */

enum BridgeHalfState { BRIDGE_HALF_STARTS = 0, BRIDGE_HALF_WAITS = 1, BRIDGE_HALF_COMES_DOWN = 2 };

typedef struct BridgeHalfVars {
    u8 pad_00[96];
    Vec4 pivot; /* 0x60 where the level puts it; the hinge is 11 below */
    f32 raised; /* 0x70 1 up, 0 down */
    s32 voice; /* 0x74 -1 none */
} BridgeHalfVars;

extern SoundVoices voice_pool;

/* The two halves of a bridge stand up by 36 degrees. They turn down in two seconds, when the ship says so or when the
   level starts with the mission done.
   Adapted from Lombyte's project (GPL-3.0) for PAL: overlays/l01/unclassified_002f9810.c, FUN_L01_002fb8a8. */
void bridge_half_update(Moby *self) {
    Moby *moby = self;
    BridgeHalfVars *vars;
    Vec4 hinge;
    Vec4 from_hinge;
    s32 voice;
    VoicePoolRow *row;

    vars = (BridgeHalfVars *)moby->pvars;
    switch (moby->state) {
        case BRIDGE_HALF_STARTS:
            qcopy(&vars->pivot, &moby->pos);
            vars->raised = 1.0f;
            moby->state = BRIDGE_HALF_WAITS;
            vars->voice = -1;
            break;
        case BRIDGE_HALF_WAITS:
            /* Once it is down, the mission is done, so it goes to COMES_DOWN and back all the time without moving. */
            if (moby->command == BRIDGE_COMES_DOWN || MISSION_STATE(moby->mission) == MISSION_DONE) {
                moby->state = BRIDGE_HALF_COMES_DOWN;
                moby->command = 0;
            }
            break;
        case BRIDGE_HALF_COMES_DOWN:
            vars->raised -= g_frame_time * 0.5f;
            if (vars->raised < 0.0f) {
                vars->raised = 0.0f;
            }
            if (vars->raised == 0.0f) {
                voice = vars->voice;
                if (voice != -1) {
                    row = (VoicePoolRow *)(VIA_BASE(voice_pool) + voice * 112);
                    if (row->owner == moby && row->state != VOICE_FREE) {
                        Sound_StopSlot(voice);
                    }
                }
                vars->voice = -1;
                moby->state = BRIDGE_HALF_WAITS;
            } else if (!voice_is_playing(moby, vars->voice)) {
                vars->voice = Moby_PlaySound(0, 4, moby);
            }
            break;
    }
    moby->rot.y = vars->raised * DEG(36);
    hinge.q = 0;
    hinge.f[2] = -BRIDGE_LENGTH;
    FastVecAdd(&hinge, &hinge, &vars->pivot);
    from_hinge.f[0] = FastCos(moby->rot.z) * BRIDGE_LENGTH * FastSin(moby->rot.y);
    from_hinge.f[1] = FastSin(moby->rot.z) * BRIDGE_LENGTH * FastSin(moby->rot.y);
    from_hinge.f[2] = FastCos(moby->rot.y) * BRIDGE_LENGTH;
    FastVecAdd(&moby->pos, &hinge, &from_hinge);
}

/* ---- Pools (751) ---- */

#define POOL_TILES 21
#define POOL_GROUPS 7

/* Each group of tiles has a cuboid; while the camera is in it, the group is drawn and has waves. */
typedef struct PoolVars {
    s32 cuboids[POOL_GROUPS]; /* 0x00 -1 none */
} PoolVars;

enum PoolState { POOL_STARTS = 0, POOL_RUNS = 1 };

extern PoolTile pool_tiles[];
extern WaterLook pool_layout;
extern f32 novalis_directional_lights[]; /* the light of the level: [4], [5] tell where it comes from */
extern u8 novalis_pool_tile_places[]; /* four numbers for each tile (pool_bind_tile) */
extern s32 pool_first[]; /* for each group: its first tile, */
extern s32 pool_count[]; /* how many tiles, */
extern s32 pool_odds[]; /* and in how many frames each tile gets a wave, on average */
extern u32 pool_tile_blocks[]; /* PoolTile.blocks of each tile when it is drawn */
extern Vec4 pool_drips[]; /* five places at the ceiling where drops start */
extern u8 pool_bubble_order[]; /* 0 to 19, first the even ones, then the odd ones */
extern s32 novalis_frame_count MACRO_ADDR;
extern s32 pool_drip_timer SDATA(pool_drip_timer); /* frames until the next drop */
extern PoolTile *novalis_pool_draw_tiles MACRO_ADDR;
extern u8 *novalis_pool_draw_places MACRO_ADDR;
extern s32 novalis_pool_draw_count MACRO_ADDR;

extern char *pool_drip(void *position, float scale);

extern u8 novalis_underwater_screen_tint_r[4] MACRO_ADDR;
extern u8 novalis_underwater_screen_tint_g[4] MACRO_ADDR;
extern u8 novalis_underwater_screen_tint_b[4] MACRO_ADDR;
extern u8 novalis_underwater_screen_tint_a[4] MACRO_ADDR;
extern u8 novalis_water_fog_red[4] MACRO_ADDR;
extern u8 novalis_water_fog_green[4] MACRO_ADDR;
extern u8 novalis_water_fog_blue[4] MACRO_ADDR;
extern f32 novalis_water_fog_near_dist MACRO_ADDR;
extern f32 novalis_water_fog_far_dist MACRO_ADDR;
extern f32 novalis_water_fog_near_intensity MACRO_ADDR;
extern f32 novalis_water_fog_far_intensity MACRO_ADDR;

/* All pools with waves, in one moby. The first frame sets up the tiles. Then it draws the groups whose cuboid the
   camera is in, with small waves at random places, and picks the colour of the water. Groups 0 and 6 are caves where
   drops fall from the ceiling. Group 5 has bubbles along a line of 11. */
void pool_tiles_and_effects_update(Moby *moby) {
    s32 *cuboids;
    s32 group;
    s32 i;
    s32 j;
    Vec4f pos_or_vel;
    Vec4f bubble_pos;
    s32 k;
    f32 along;
    f32 zero;
    u8 *tex;
    s32 n;
    s32 t;
    PoolTile *tiles;

    cuboids = (s32 *)((PoolVars *)moby->pvars)->cuboids;
    switch (moby->state) {
        case POOL_STARTS:
            moby->state = POOL_RUNS;
            moby->update_dist = 255;
            moby->pos.z = moby->pos.z + 0.5f;
            pool_init_tiles(pool_tiles, POOL_TILES);
            zero = 0.0f;
            pool_tiles[15].flat_edges = POOL_FLAT_FIRST_COLUMN;
            pool_tiles[16].scroll_speed[0] = -0.0016f;
            pool_tiles[15].scroll_speed[0] = -0.0016f;
            pool_tiles[14].scroll_speed[0] = -0.0016f;
            pool_tiles[16].scroll_speed[1] = zero;
            pool_tiles[13].scroll_speed[0] = -0.0016f;
            pool_tiles[14].scroll_speed[1] = zero;
            pool_tiles[15].scroll_speed[1] = zero;
            pool_tiles[13].scroll_speed[1] = zero;
            pool_set_scale(1.0f);
            {
                WaterLook *layout;
                f32 heading;

                layout = &pool_layout;
                layout->tile_width = 16.0f;
                layout->tile_height = 16.0f;
                layout->first_x = -8.0f;
                layout->first_y = -8.0f;
                layout->step_x = 1.0f;
                layout->step_y = 1.0f;
                layout->mirror_scale = 0.9f;
                layout->wave_rate = 0.1f;
                /* 45 degrees down. Of length 0.82, not 1: 0.57735 is 1 / sqrt(3). */
                heading = fast_atan2(novalis_directional_lights[4], novalis_directional_lights[5]);
                layout->light_x = FastCos(heading) * 0.57735f;
                layout->light_y = FastSin(heading) * 0.57735f;
                layout->light_z = -0.57735f;
                layout->texture = 41;
                layout->second_texture = 42;
                layout->second_alpha = 28;
                layout->alpha = 64;
            }
            novalis_pool_draw_count = POOL_TILES;
            novalis_water_fog_near_dist = zero;
            tex = novalis_pool_tile_places;
            novalis_water_fog_far_dist = 32768.0f;
            novalis_water_fog_near_intensity = 255.0f;
            novalis_water_fog_far_intensity = 48.0f;
            novalis_pool_draw_tiles = pool_tiles;
            novalis_pool_draw_places = novalis_pool_tile_places;
            for (t = 0; t < POOL_TILES; t++) {
                pool_bind_tile(&pool_tiles[t], tex + t * 16);
            }
            for (n = 0; n < POOL_TILES; n++) {
                PoolTile *tile = &pool_tiles[n];
                tiles = pool_tiles;

                for (j = 0; j < 2; j++) {
                    f32 x = tile->x + random_float_between(-6.0f, 6.0f);
                    f32 y = tile->y + random_float_between(-6.0f, 6.0f);

                    pool_ripple(x, y, 2.0f, 0.2f, tiles, POOL_TILES);
                }
            }
            break;
        case POOL_RUNS:
            group = -1;
            for (i = 0; i < POOL_GROUPS; i++) {
                if (*(s32 *)((u8 *)cuboids + (i << 2)) == -1 ||
                    is_point_in_cuboid(novalis_camera_pos, *(s32 *)((u8 *)cuboids + (i << 2))) == 0) {
                    for (k = 0; k < pool_count[i]; k++) {
                        pool_tiles[pool_first[i] + k].blocks = 0;
                    }
                } else {
                    group = i;
                    for (j = 0; j < pool_count[i]; j++) {
                        tiles = pool_tiles;
                        tiles[pool_first[i] + j].blocks = pool_tile_blocks[pool_first[i] + j];
                        if (random_integer_below(pool_odds[i]) == 0) {
                            f32 x = tiles[pool_first[i] + j].x + random_float_between(-4.0f, 4.0f);
                            f32 y = tiles[pool_first[i] + j].y + random_float_between(-4.0f, 4.0f);

                            ((void (*)(f32, f32, f32, f32, void *, s32, s32))pool_splash)(
                                x, y, 1.0f, -0.05f, novalis_pool_draw_tiles + pool_first[i] + j, 1, 1);
                        }
                    }
                }
            }
            if (group >= 0) {
                if (group > 0 && group < 4) {
                    novalis_underwater_screen_tint_r[0] = 0;
                    novalis_underwater_screen_tint_g[0] = 40;
                    novalis_underwater_screen_tint_b[0] = 48;
                    novalis_underwater_screen_tint_a[0] = 64;
                    novalis_water_fog_red[0] = 0;
                    novalis_water_fog_green[0] = 40;
                    novalis_water_fog_blue[0] = 48;
                } else {
                    novalis_underwater_screen_tint_r[0] = 24;
                    novalis_underwater_screen_tint_g[0] = 48;
                    novalis_underwater_screen_tint_b[0] = 144;
                    novalis_underwater_screen_tint_a[0] = 48;
                    novalis_water_fog_red[0] = 24;
                    novalis_water_fog_green[0] = 48;
                    novalis_water_fog_blue[0] = 144;
                }
            }
            pool_flush(pool_tiles, POOL_TILES);
            AddDrawCallback(render_level_water_grids_l01, moby);
            if (group == 0 || group == 6) {
                pool_drip_timer--;
                if (pool_drip_timer <= 0) {
                    qcopy(&pos_or_vel, &pool_drips[random_integer_below(5)]);
                    pos_or_vel.x = pos_or_vel.x + random_float_between(-0.15f, 0.15f);
                    pos_or_vel.y = pos_or_vel.y + random_float_between(-0.15f, 0.15f);
                    pool_drip(&pos_or_vel, 0.2f);
                    pool_drip_timer = random_int_between(300, 1200);
                }
            }
            if (group == 5) {
                /* One ring that drifts, at the next of 20 places along the line, and small bubbles at random ones. */
                along = pool_bubble_order[novalis_frame_count % 20] / 20.0f;
                pos_or_vel.x = 0.02f;
                pos_or_vel.y = 0.0f;
                pos_or_vel.z = 0.0f;
                bubble_pos.x = random_float_between(-0.6f, 0.6f) + 177.0f;
                bubble_pos.y = along * -11.0f + 176.0f + random_float_between(-0.1f, 0.1f);
                bubble_pos.z = 39.0f;
                spawn_pool_bubbles_particle(&bubble_pos, &pos_or_vel, 1.0f, random_float_between(0.4f, 0.5f));
                pos_or_vel.x = 0.0f;
                pos_or_vel.y = 0.0f;
                pos_or_vel.z = 0.0f;
                for (along = pos_or_vel.x; along < 1.0f; along += 0.05f) {
                    if (random_integer_below(32) == 0) {
                        bubble_pos.x = random_float_between(-0.6f, 0.6f) + 178.0f;
                        bubble_pos.y = along * -11.0f + 176.0f + random_float_between(-0.1f, 0.1f);
                        bubble_pos.z = random_float_between(-0.2f, 0.0f) + 39.0f;
                        spawn_pool_bubble_particle(&bubble_pos, &pos_or_vel, random_float_between(4.0f, 10.0f));
                    }
                }
            }
            break;
    }
}

/* ---- Green mushroom (754) ---- */

/* The states of the green mushroom and of the tall shroom. */
enum ShroomState { SHROOM_STARTS = 0, SHROOM_STANDS = 1, SHROOM_BREAKS = 2 };

extern float novalis_zero_vec[] MACRO_ADDR;

/* A mushroom that any hit with damage breaks: some bolts and a sound, four pieces of its cap in a ring, and a stump
   that stays.
   Adapted from Lombyte's project (GPL-3.0) for PAL: overlays/l01/unclassified_002f9810.c, FUN_L01_002fd9a0. */
void green_mushroom_update(Moby *moby) {
    Moby *mushroom = moby;
    HitMessage *hit;
    s32 was_hit;
    s32 i;
    f32 angle;
    f32 scale_ratio;
    Vec4A piece_pos;
    Vec4A piece_rot;

    was_hit = 0;
    hit = (HitMessage *)MobyGetHitMessage(mushroom, HIT_FROM_MOBY, 0);
    switch (mushroom->state) {
        case SHROOM_STARTS:
            mushroom->state = SHROOM_STANDS;
            break;
        case SHROOM_STANDS:
            if (hit != 0 && hit->damage > 0.0f) {
                was_hit = 1;
            }
            if (was_hit) {
                mushroom->state = SHROOM_BREAKS;
            }
            break;
        case SHROOM_BREAKS:
            Moby_PlaySound(0, 0, mushroom);
            spawn_proximity_gated_bolts(mushroom);
            scale_ratio = mushroom->scale / mushroom->pclass->scale;
            i = 0;
            do {
                angle = (f32)i * DEG(90);
                clear_vector(&piece_rot);
                piece_rot.z = FastAddRots(angle, DEG(50));
                piece_pos.x = FastCos(angle) * -0.57f * scale_ratio;
                piece_pos.y = FastSin(angle) * -0.57f * scale_ratio;
                piece_pos.z = 0.0f;
                FastVecAdd(&piece_pos, &piece_pos, &mushroom->pos);
                piece_pos.z += scale_ratio * 1.2f;
                SpawnBreakFragment(mushroom, MOBY_CLASS_GREEN_MUSHROOM_PIECE, (float *)&piece_pos, &piece_rot, 0, 0,
                                   0.0f, novalis_zero_vec, novalis_zero_vec, novalis_zero_vec);
                i++;
            } while (i < 4);
            spawn_moby_from_placement(mushroom, MOBY_CLASS_SHROOM_STUMP);
            DeleteMoby(mushroom);
            break;
    }
}

/* ---- Rippling water layers (761) ---- */

#define RIPPLING_LAYERS 4

extern void call_through_wrapper(void *);

extern ScrollLayer rippling_scroll_layers[];
/* The moby comes in $a0 and is not used. */
void draw_rippling_scroll_layers(void *moby) {
    prepare_strip_drawing(moby);
    update_and_draw_scrolling_overlay_layers(RIPPLING_LAYERS, rippling_scroll_layers);
}

extern s32 rippling_scroll_layers_vertices_rippled SDATA(rippling_scroll_layers_vertices_rippled);

/* Four layers of water that rise and fall by 0.05, once in 64 frames. The first frame lowers them by 0.45 and gives
   each corner its two heights: every other corner is high when its neighbours are low. Then only the mix changes.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l01/gameplay/entities/002f9810.c, FUN_L01_002feb58. */
void rippling_scroll_layers_update(void *moby) {
    s32 i;
    s32 g;
    s32 j;
    s32 phase;
    s32 layer;
    s32 corner;
    ScrollLayerVertex *vertex;
    ScrollLayerVertex *pair;
    f32 mix;

    if (rippling_scroll_layers_vertices_rippled == 0) {
        rippling_scroll_layers_vertices_rippled = 1;
        for (i = 0; i < RIPPLING_LAYERS; i++) {
            vertex = (rippling_scroll_layers + i)->verts;
            for (j = 0; j < (rippling_scroll_layers + i)->count; j++) {
                vertex->z[1] = vertex->z[0] = vertex->z[0] - 0.45f;
                vertex++;
            }
        }
        phase = 1;
        for (layer = 0; layer < RIPPLING_LAYERS; layer++) {
            phase--;
            pair = (rippling_scroll_layers + layer)->verts;
            for (corner = 0; corner < (rippling_scroll_layers + layer)->count; corner += 2) {
                if (phase & 1) {
                    pair[0].z[0] += 0.05f;
                    pair[0].z[1] -= 0.05f;
                    pair[1].z[0] -= 0.05f;
                    pair[1].z[1] += 0.05f;
                } else {
                    pair[0].z[0] -= 0.05f;
                    pair[0].z[1] += 0.05f;
                    pair[1].z[0] += 0.05f;
                    pair[1].z[1] -= 0.05f;
                }
                pair += 2;
                phase++;
            }
        }
    }
    mix = FastSin((IntToFloat(novalis_frame_count & 63) - 32.0f) * 0.09817477f /* 2 pi / 64 */);
    mix = mix * 0.5f + 0.5f;
    for (g = RIPPLING_LAYERS - 1; g >= 0; g--) {
        rippling_scroll_layers[g].height_mix = mix;
    }
    AddDrawCallback(draw_rippling_scroll_layers, moby);
}

/* ---- Sliding door (768, 769) ---- */

enum DoorState { DOOR_STARTS = 0, DOOR_CLOSED = 1, DOOR_OPENS = 2, DOOR_OPEN = 3, DOOR_CLOSES = 4 };

typedef struct DoorVars {
    Vec4 home; /* 0x00 where it is closed */
    f32 open; /* 0x10 0 to 1 */
    f32 radius; /* 0x14 it opens when the hero is this near */
} DoorVars;

#define DOOR_WIDTH 2.0f
#define DOOR_TICKS 20.0f

/* Both halves of four doors; only the left one makes the sound. They slide open in a third of a second when the hero is
   near and at the same height, and close when the hero and the camera are away.
   Adapted from Lombyte's project (GPL-3.0) for PAL: overlays/l01/unclassified_002f9810.c, FUN_L01_002fed68. */
void sliding_door_half_update_l01(Moby *moby) {
    DoorVars *vars;
    Vec4 *hero_pos;
    Vec4 offset;
    float farther;

    vars = (DoorVars *)moby->pvars;
    switch (moby->state) {
        case DOOR_STARTS:
            qcopy(&vars->home, &moby->pos);
            vars->open = 0.0f;
            moby->state = DOOR_CLOSED;
            break;
        case DOOR_CLOSED:
            hero_pos = &g_hero.motion.pos;
            if (vec_distance_xy(vars, hero_pos) < vars->radius && absolute_float(moby->pos.z - hero_pos->f[2]) < 2.0f) {
                moby->state = DOOR_OPENS;
                if (moby->oclass == MOBY_CLASS_DOOR_LEFT) {
                    Moby_PlaySound(0, 0, moby);
                }
            }
            break;
        case DOOR_OPENS:
            vars->open += 1.0f / scale_frames(DOOR_TICKS);
            if (vars->open >= 1.0f) {
                vars->open = 1.0f;
                moby->state = DOOR_OPEN;
            }
            break;
        case DOOR_OPEN:
            farther = 1.1f; /* a little farther than for opening */
            if (vec_distance_xy(vars, &g_hero.motion.pos) > vars->radius * farther &&
                vec_distance_xy(vars, novalis_camera_pos) > vars->radius * farther) {
                moby->state = DOOR_CLOSES;
                if (moby->oclass == MOBY_CLASS_DOOR_LEFT) {
                    Moby_PlaySound(0, 0, moby);
                }
            }
            break;
        case DOOR_CLOSES:
            hero_pos = &g_hero.motion.pos;
            if (vec_distance_xy(vars, hero_pos) < vars->radius && absolute_float(moby->pos.z - hero_pos->f[2]) < 2.0f) {
                moby->state = DOOR_OPENS;
            } else {
                vars->open -= 1.0f / scale_frames(DOOR_TICKS);
                if (vars->open <= 0.0f) {
                    vars->open = 0.0f;
                    moby->state = DOOR_CLOSED;
                }
            }
            break;
    }
    offset.f[0] = FastCos(moby->rot.z) * vars->open * (moby->oclass == MOBY_CLASS_DOOR_LEFT ? DOOR_WIDTH : -DOOR_WIDTH);
    offset.f[1] = FastSin(moby->rot.z) * vars->open * (moby->oclass == MOBY_CLASS_DOOR_LEFT ? DOOR_WIDTH : -DOOR_WIDTH);
    offset.f[2] = 0.0f;
    moby->pos.x = vars->home.f[0] + offset.f[0];
    moby->pos.y = vars->home.f[1] + offset.f[1];
}

/* ---- Pipe (778) and broken pipe (779) ---- */

typedef struct PipeVars {
    s32 min_count; /* 0x00 of something that is not made any more: see pipe_update_l01 */
    s32 max_count; /* 0x04 */
} PipeVars;

typedef struct BrokenPipeVars {
    s32 voice; /* 0x00 -1 none */
} BrokenPipeVars;

extern char *spawn_broken_pipe(char *owner);

/* A pipe that any hit with damage breaks: 150 puffs of smoke from its end, and the broken pipe (779) takes its
   place. */
void pipe_update_l01(Moby *moby) {
    PipeVars *vars = (PipeVars *)moby->pvars;
    struct HitMessage *hit = (struct HitMessage *)MobyGetHitMessage(moby, HIT_FROM_MOBY, 0);
    moby->hit_slot = MOBY_NO_HIT; /* no hit */
    if (hit != 0 && 0.0f < hit->damage) {
        Vec4 pos;
        Vec4 vel;
        int count = random_integer_below(vars->max_count - vars->min_count + 1) + vars->min_count;
        int puff;
        /* A loop without a body: what it made min_count to max_count times is gone. */
        if (count > 0) {
            do {
                count--;
            } while (count != 0);
        }
        Moby_PlaySound(0, 0, moby);
        for (puff = 149; puff >= 0;) {
            float value, speed;
            pos.q = 0;
            pos.f[0] = -0.2f;
            pos.f[2] = 1.2f;
            puff--;
            FastVecAdd(&pos, &pos, &moby->pos);
            value = FastCos(random_angle_radians());
            speed = random_float_between(1.5f, 3.0f);
            value = value * (speed * g_frame_time);
            vel.f[0] = value;
            value = FastSin(random_angle_radians());
            speed = random_float_between(1.5f, 3.0f);
            value = value * (speed * g_frame_time);
            vel.f[1] = value;
            vel.f[2] = 0;
            vel.f[2] = random_float_between(vel.f[2], 3.0f) * g_frame_time;
            value = random_float_between(125000.0f, 175000.0f);
            spawn_growing_particle(&pos, &vel, 0x207F7F7F, 0x272727, value, scale_ticks(random_int_between(45, 60)));
        }
        spawn_broken_pipe(moby);
        DeleteMoby(moby);
    }
}
/* KEPT: two arguments; without the second one, its register is not set. */
extern void moby_build_matrix_v(void *, int) __asm__("func_L00_00251E30");

/* Puts a broken pipe where `owner` is. Returns 0 when there is no free moby. */
char *spawn_broken_pipe(char *owner) {
    Moby *moby = CreateMoby(MOBY_CLASS_BROKEN_PIPE);
    if (moby != 0) {
        BrokenPipeVars *vars;
        moby->update_dist = 32;
        moby->draw_dist = 255;
        moby->visible = 1;
        moby->state = 0;
        vars = (BrokenPipeVars *)moby->pvars;
        *(unsigned long *)&moby->light = *(unsigned long *)&((Moby *)owner)->light;
        qcopy(&moby->pos, &((Moby *)owner)->pos);
        qcopy(&moby->rot, &((Moby *)owner)->rot);
        vars->voice = -1;
        moby_build_matrix_v(moby, -1);
    }
    return moby;
}

/* The broken pipe: a sound that goes on, and two puffs of smoke in every frame.
   Adapted from Lombyte's project (GPL-3.0) for PAL: overlays/l01/unclassified_002f9810.c, FUN_L01_002ffb28. */
void broken_pipe_update(Moby *moby) {
    BrokenPipeVars *vars;
    Vec4 pos;
    Vec4 vel;
    Vec4 local_vel;
    float size;
    int i;

    vars = (BrokenPipeVars *)moby->pvars;
    if (voice_is_playing(moby, vars->voice) == 0) {
        vars->voice = Moby_PlaySound(0, 4, moby);
    }
    for (i = 0; i < 2; i++) {
        pos.q = 0;
        local_vel.q = 0;
        pos.f[0] = -0.2f;
        pos.f[2] = 1.2f;
        local_vel.f[0] = random_float_between(0.8f, 1.2f) * (g_frame_time * 3.0f);
        local_vel.f[2] = random_float_between(0.8f, 1.2f) * (g_frame_time + g_frame_time);
        vel.q = local_vel.q;
        transform_vector_by_basis(&vel, &vel, &moby->rot_row0);
        FastVecAdd(&pos, &pos, &moby->pos);
        size = random_float_between(125000.0f, 175000.0f);
        spawn_growing_particle(&pos, &vel, 0x207F7F7F, 0x272727, size, scale_ticks(random_int_between(45, 60)));
    }
}

/* ---- Drop from a ceiling (787) ---- */

typedef struct DropVars {
    Vec4A vel; /* 0x00 per frame */
    f32 gravity; /* 0x10 */
    s32 timer; /* 0x14 frames left */
    s32 landed; /* 0x18 */
    f32 spin; /* 0x1C */
} DropVars;

extern float g_frame_time_sq MACRO_ADDR;

/* Lets a drop fall from `position`. It has `scale` times its normal size and turns by up to 3.6 degrees a frame. */
char *pool_drip(void *position, float scale) {
    Moby *moby = CreateMoby(MOBY_CLASS_POOL_DROP);
    if (moby) {
        DropVars *vars = (DropVars *)moby->pvars;
        copy_hero_light(moby);
        moby->rot.x = 0.0f;
        moby->scale *= scale;
        moby->draw_dist = 64;
        moby->update_dist = 255;
        moby->rot.z = random_angle_radians();
        qcopy(&moby->pos, position);
        qzero(&vars->vel);
        {
            float vel_z = -g_frame_time;
            float acceleration = g_frame_time_sq * 15.0f;
            vars->vel.z = vel_z;
            vars->gravity = acceleration;
        }
        vars->timer = 120;
        vars->spin = random_float_between(0.0031415929552167654f, 0.06283185631036758f);
        moby_build_matrix(moby);
    }
    return moby;
}
extern Vec4 novalis_coll_hit_point;

/* A drop from a ceiling. In water it makes a sound, a wave and a splash of 16 small drops; then it sinks slowly, gets
   smaller and is gone after 120 frames. On anything else it just disappears. */
void pool_drop_update(Moby *moby) {
    float new_pos[4];
    float splash_pos[4];
    float vel[4];
    DropVars *vars = (DropVars *)moby->pvars;
    vars->vel.z -= vars->gravity;
    moby->rot.x += vars->spin;
    FastVecAdd(new_pos, &moby->pos, vars);
    if (coll_line(&moby->pos, new_pos, COLL_NO_SHAPES, 0, 0)) {
        int i;
        char *splash;
        if (CollType() == GROUND_WATER) {
            if (vars->landed == 0) {
                Moby_PlaySound(0, 0, moby);
            }
            pool_splash(novalis_pool_draw_tiles, novalis_pool_draw_count, 1, moby->pos.x, moby->pos.y, 0.5f, -0.35f);
            {
                float tick = g_frame_time;
                float tick_squared = g_frame_time_sq;
                vars->landed = 1;
                vars->timer = 120;
                vars->spin = 0.0f;
                vars->vel.z = tick * -1.5f;
                vars->gravity = tick_squared * 0.8f;
            }
            splash_pos[0] = moby->pos.x;
            splash_pos[1] = moby->pos.y;
            splash_pos[2] = novalis_coll_hit_point.f[2];
            splash = spawn_burst_moby(splash_pos, 2.0f);
            if (splash != 0) {
                ((Moby *)splash)->alpha = 112;
            }
            for (i = 0; i < 16; i++) {
                float angle = random_angle_radians();
                float speed = random_float_between(g_frame_time * 0.0f, g_frame_time * 3.0f);
                vel[0] = FastCos(angle) * speed;
                vel[1] = FastSin(angle) * speed;
                vel[2] = random_float_between(g_frame_time * 3.0f, g_frame_time * 6.5f);
                {
                    int life = random_int_between(90, 120);
                    spawn_drop_particle(splash_pos, vel, random_integer_below(2), life);
                }
            }
        } else {
            DeleteMoby(moby);
            return;
        }
    }
    qcopy(&moby->pos, new_pos);
    if (vars->landed != 0) {
        moby->scale *= 0.99f;
    }
    if (fast_dec_timer(&vars->timer)) {
        DeleteMoby(moby);
    }
}

/* ---- Beehive (815) ---- */

enum BeehiveState { BEEHIVE_STARTS = 0, BEEHIVE_SPAWNS = 1 };

typedef struct BeehiveVars {
    s32 group; /* 0x00 of the mobys that it brings back, below 0 none */
    s32 unk_04; /* 0x04 -1 in the level; nothing reads it */
    s32 count; /* 0x08 how many it has brought back */
} BeehiveVars;

extern Moby *initialize_beehive_spawn_moby(Moby *);
extern int truncate_float_to_s32(float);
extern s32 l01_beehive_spawn_attempt_limit SDATA(l01_beehive_spawn_attempt_limit); /* 5 */

/* When no enemy of its group is left except those that wait as AMOEBOID_SPARE, a beehive lets one of these fall out,
   up to five times: the knockback goes away from the hero, but its speeds are 0. What falls out are amoeboids
   (assumed: the variables and the states are theirs). In the level no beehive has a group (data), so it does nothing.
   Adapted from Lombyte's project (GPL-3.0) for PAL: overlays/l01/unclassified_002f9810.c, FUN_L01_003021b8. */
void beehive_update(Moby *moby) {
    BeehiveVars *vars = (BeehiveVars *)moby->pvars;
    Moby *spawned;
    AmoeboidVars *spawned_vars;
    f32 part;

    switch (moby->state) {
        case BEEHIVE_STARTS:
            moby->state = BEEHIVE_SPAWNS;
            break;
        case BEEHIVE_SPAWNS:
            if (vars->group < 0) {
                break;
            }
            if (count_active_moby_group_members(vars->group, AMOEBOID_SPARE) != 0) {
                break;
            }
            if (vars->count >= l01_beehive_spawn_attempt_limit) {
                break;
            }
            vars->count++;
            spawned = initialize_beehive_spawn_moby(moby);
            if (spawned != 0) {
                spawned_vars = (AmoeboidVars *)spawned->pvars;
                part = 0.8f;
                spawned_vars->knock.flags = 8;
                spawned_vars->knock.radius = truncate_float_to_s32(spawned_vars->size * part * 1024.0f);
                spawned_vars->knock.height = spawned_vars->size * part;
                spawned_vars->knock.top_anim_time = 7.0f;
                spawned_vars->knock.land_anim_time = 13.0f;
                spawned_vars->knock.speed = 0;
                spawned_vars->knock.rise_speed = 0;
                InitKnockback(
                    spawned, &spawned_vars->knock,
                    FastAddRots(fast_atan2(g_hero.motion.pos.f[0] - moby->pos.x, g_hero.motion.pos.f[1] - moby->pos.y),
                                DEG(180)),
                    5, 8, 0);
                spawned->state = AMOEBOID_LANDS;
            }
            break;
    }
}

/* Takes the first moby of the beehive's group that is not gone, puts it at the beehive, and makes it visible, solid and
   a target again. */
Moby *initialize_beehive_spawn_moby(Moby *owner) {
    Moby *beehive = owner;
    Moby *spawned;
    AmoeboidVars *vars;

    spawned = 0;
    get_first_moby_in_group((int *)&spawned, ((BeehiveVars *)beehive->pvars)->group, 0, 0);
    vars = (AmoeboidVars *)spawned->pvars;
    spawned->update_dist = 128;
    spawned->draw_dist = 128;
    spawned->light = beehive->light;
    spawned->visible = 1;
    spawned->collision = spawned->pclass->collision;
    spawned->flags |= MOBY_IS_TARGET | 0x20;
    spawned->scale = spawned->pclass->scale;
    {
        Moby *copy = spawned;
        qcopy(&copy->pos, &beehive->pos);
        qcopy(&copy->rot, &beehive->rot);
    }
    vars->info.health = 3.0f;
    vars->size = 1.0f;
    vars->walk.radius = truncate_float_to_s32(819.2f);
    vars->sight = 30.0f;
    moby_build_matrix(spawned);
    return spawned;
}

/* ---- Underside of the green mushroom (1042) ---- */

/* The underside of each green mushroom, a moby of its own in the same place. A hit takes it away together with the
   mushroom. */
void mushroom_underside_update(void *moby) {
    struct HitMessage *hit = (struct HitMessage *)MobyGetHitMessage(moby, HIT_FROM_MOBY, 0);
    if (hit != 0 && hit->damage > 0.0f) {
        DeleteMoby(moby);
    }
}

/* ---- Pulsing water layers (1225) ---- */

#define PULSING_LAYERS 3

extern ScrollLayer l01_sine_modulated_scroll_layers[];

/* Three layers of water that rise and fall once in 64 frames, all together. The mix is for the next frame. */
void draw_pulsing_scroll_layers(void *moby) {
    float *mix_ptr;
    float mix;
    int i;
    prepare_strip_drawing(moby);
    update_and_draw_scrolling_overlay_layers(PULSING_LAYERS, l01_sine_modulated_scroll_layers);
    mix = FastSin((IntToFloat(novalis_frame_count & 63) - 32.0f) * 0.09817477f /* 2 pi / 64 */) * 0.5f + 0.5f;
    /* KEPT: from the last layer back to the first, 24 floats each. */
    mix_ptr = &l01_sine_modulated_scroll_layers[2].height_mix;
    for (i = 2; i >= 0; i--) {
        *mix_ptr = mix;
        mix_ptr -= sizeof(ScrollLayer) / 4;
    }
}

/* Keeps the moby of the pulsing layers awake at any distance and draws them. */
void pulsing_scroll_layers_update(unsigned char *moby) {
    int value = 255;
    ((Moby *)moby)->draw_dist = value;
    ((Moby *)moby)->update_dist = value;
    AddDrawCallback((void *)draw_pulsing_scroll_layers, moby);
}

/* ---- Help messages (1341) ---- */

typedef struct HelpHintVars {
    s32 unk_00[5]; /* 0x00 cuboids (assumed): 58, 61, 62, 59 and 60 in the level; nothing reads them */
    s32 unk_14; /* 0x14 only set to 0 */
    s32 timer; /* 0x18 counts down, but nothing here reads it */
    s32 unk_1C; /* 0x1C a cuboid (assumed): 63 in the level; nothing reads it */
    s32 water_cuboids[2]; /* 0x20 */
    s32 no_dive_hint; /* 0x28 stays 0 */
    s32 water_frames; /* 0x2C how long the hero swims at the top of the water */
    s32 crank_cuboid; /* 0x30 */
    s32 crank_tries; /* 0x34 how often the hero let go of a crank that was not turned all the way */
    s32 look_cuboid; /* 0x38 */
    s32 map_cuboid; /* 0x3C */
} HelpHintVars;

#define HINT_CAN_SHOW (novalis_help_popup_state.state == HELP_CLOSED && novalis_help_popup_state.pending == -1)

extern unsigned char level_available[]; /* the player has the coordinates of the planet */
extern MoveUsage usage_stats[];
extern MoveUsage help_records[];
extern HelpState novalis_help_popup_state;
extern int novalis_look_stat_timer MACRO_ADDR; /* -1: looking around has been counted */
extern int novalis_look_stat_count MACRO_ADDR; /* how often the player looked around */
extern Moby *novalis_updated_mobys MACRO_ADDR;
extern int gameplay_event_frame_count MACRO_ADDR;
extern int hero_max_health MACRO_ADDR;

enum HelpHintState { HELP_HINTS_START = 0, HELP_HINTS_RUN = 1 };

/* The hero stands or runs, or something else moves them. */
#define HERO_IS_ON_FOOT \
    ((u32)g_hero.state.control_mode < HERO_MODE_FALL || g_hero.state.control_mode == HERO_MODE_NO_CONTROL)

/* Shows the help messages of the level: how to rise in water after the hero drowned, what to do with the coordinates of
   one or two planets, the map, looking around, Bolt Cranks, diving, and Nanotech. */
void HelpHintDirectorUpdate(Moby *moby) {
    HelpHintVars *vars;
    Moby *crank;
    Moby *ball;
    s32 ticks_since_map;

    vars = (HelpHintVars *)moby->pvars;
    fast_dec_timer(&vars->timer);
    switch (moby->state) {
        case HELP_HINTS_START:
            vars->unk_14 = 0;
            moby->update_dist = 255;
            moby->state = HELP_HINTS_RUN;
            vars->no_dive_hint = 0;
            break;
        case HELP_HINTS_RUN:
            if (novalis_frame_count < scale_ticks(400) && usage_stats[USAGE_DROWN].count != 0 &&
                usage_stats[USAGE_SWIM_HARD_PRESS].count == 0) {
                if (scale_ticks(gameplay_event_frame_count) - usage_stats[USAGE_DROWN].last_time * USAGE_TIME_UNIT <
                        scale_ticks(1100) &&
                    help_records[HELP_RECORD_RISE_QUICKLY].level_mask >= 0) {
                    help_request(HELP_RISE_QUICKLY, HELP_RECORD_RISE_QUICKLY);
                }
            }
            if (novalis_frame_count < scale_ticks(400) && usage_stats[USAGE_DROWN_TAPPING_CROSS].count != 0) {
                if (scale_ticks(gameplay_event_frame_count) -
                            usage_stats[USAGE_DROWN_TAPPING_CROSS].last_time * USAGE_TIME_UNIT <
                        scale_ticks(1100) &&
                    help_records[HELP_RECORD_HOLD_TO_RISE].level_mask >= 0) {
                    help_request(HELP_HOLD_TO_RISE, HELP_RECORD_HOLD_TO_RISE);
                }
            }
            if (novalis_game_mode == GAME_MODE_PLAY) {
                if (level_available[LEVEL_KERWAN] != 0 && level_available[LEVEL_ARIDIA] == 0 && HINT_CAN_SHOW &&
                    help_records[HELP_RECORD_USE_MAP_FOR_PLANETS].count == 0) {
                    help_request(HELP_USE_MAP_FOR_PLANETS, HELP_RECORD_USE_MAP_FOR_PLANETS);
                } else if (level_available[LEVEL_KERWAN] == 0 && level_available[LEVEL_ARIDIA] != 0 && HINT_CAN_SHOW &&
                           help_records[HELP_RECORD_USE_MAP_FOR_ARIDIA].count == 0) {
                    help_request(HELP_USE_MAP_FOR_ARIDIA, HELP_RECORD_USE_MAP_FOR_ARIDIA);
                } else if (level_available[LEVEL_KERWAN] != 0 && level_available[LEVEL_ARIDIA] != 0 && HINT_CAN_SHOW &&
                           help_records[HELP_RECORD_USE_SHIP_FOR_PLANETS].count == 0 &&
                           help_records[HELP_RECORD_USE_MAP_FOR_PLANETS].count == 0) {
                    help_request(HELP_USE_SHIP_FOR_PLANETS, HELP_RECORD_USE_SHIP_FOR_PLANETS);
                }
            }
            if (is_point_in_cuboid(&g_hero.motion.pos, vars->map_cuboid) && HERO_IS_ON_FOOT && HINT_CAN_SHOW) {
                /* An hour of play without the map, and not shown on this level yet. */
                ticks_since_map =
                    scale_ticks(gameplay_event_frame_count) - usage_stats[USAGE_MAP].last_time * USAGE_TIME_UNIT;
                if (scale_ticks(216000) < ticks_since_map &&
                    (u32)(help_records[HELP_RECORD_OPEN_MAP].level_mask & (1 << g_current_level_index)) < 1) {
                    help_request(HELP_OPEN_MAP, HELP_RECORD_OPEN_MAP);
                }
            }
            if (is_point_in_cuboid(&g_hero.motion.pos, vars->look_cuboid) && HERO_IS_ON_FOOT &&
                novalis_look_stat_count < 3 && HINT_CAN_SHOW && help_records[HELP_RECORD_LOOK_AROUND].count == 0) {
                help_request(HELP_LOOK_AROUND, HELP_RECORD_LOOK_AROUND);
            }
            if (is_point_in_cuboid(&g_hero.motion.pos, vars->look_cuboid) && HERO_IS_ON_FOOT &&
                g_hero.state.current == HERO_STATE_LOOK && novalis_look_stat_timer == -1 && HINT_CAN_SHOW &&
                help_records[HELP_RECORD_LOOK_AROUND].count != 0 &&
                help_records[HELP_RECORD_LOOK_AROUND_WEAPONS].count == 0) {
                help_request(HELP_LOOK_AROUND_WEAPONS, HELP_RECORD_LOOK_AROUND_WEAPONS);
            }
            if (help_records[HELP_RECORD_BOLT_CRANK].count < 2 &&
                is_point_in_cuboid(&g_hero.motion.pos, vars->crank_cuboid) && g_hero.state.prev == HERO_STATE_CRANK &&
                g_hero.state_timer == 0) {
                for (crank = novalis_updated_mobys; crank != 0; crank = crank->next) {
                    if (crank->oclass == MOBY_CLASS_BOLT_CRANK &&
                        fast_vec_dist(&crank->pos, &g_hero.motion.pos) < 3.0f && *(f32 *)crank->pvars != 1.0f) {
                        vars->crank_tries++;
                        if (vars->crank_tries == 3 || vars->crank_tries == 6) {
                            help_request(HELP_BOLT_CRANK, HELP_RECORD_BOLT_CRANK);
                        }
                    }
                }
            }
            if (g_hero.state.control_mode == HERO_MODE_WATER_SURFACE && vars->no_dive_hint == 0 && HINT_CAN_SHOW &&
                (is_point_in_cuboid(&g_hero.motion.pos, vars->water_cuboids[0]) ||
                 is_point_in_cuboid(&g_hero.motion.pos, vars->water_cuboids[1]))) {
                vars->water_frames++;
                if (is_point_in_cuboid(&g_hero.motion.pos, vars->water_cuboids[0]) &&
                    scale_ticks(240) < vars->water_frames && usage_stats[USAGE_DIVE_HINT].count == 0) {
                    help_request(HELP_DIVE_AND_RISE, HELP_RECORD_DIVE_AND_RISE);
                    COUNT_USE(usage_stats[USAGE_DIVE_HINT])
                } else if (is_point_in_cuboid(&g_hero.motion.pos, vars->water_cuboids[1]) &&
                           scale_ticks(360) < vars->water_frames && usage_stats[USAGE_DIVE_HINT_2].count == 0) {
                    help_request(HELP_DIVE_AND_RISE, HELP_RECORD_DIVE_AND_RISE);
                    COUNT_USE(usage_stats[USAGE_DIVE_HINT_2])
                }
            } else if (g_hero.state.control_mode == HERO_MODE_SWIM) {
                help_records[HELP_RECORD_DIVE_AND_RISE].count = HELP_RECORD_NEVER;
            } else {
                vars->water_frames = 0;
            }
            for (ball = novalis_updated_mobys; ball != 0; ball = ball->next) {
                if (ball->oclass == MOBY_CLASS_NANOTECH_BALL && fast_vec_dist(&ball->pos, &g_hero.motion.pos) < 10.0f &&
                    HINT_CAN_SHOW && help_records[HELP_RECORD_NANOTECH_HURT].count == 0 &&
                    help_records[HELP_RECORD_NANOTECH].count == 0 && usage_stats[USAGE_NANOTECH_HINT].count == 0 &&
                    is_nanotech_ball_in_crate(ball) == 0) {
                    if (g_hero.health.hp < hero_max_health) {
                        COUNT_USE(usage_stats[USAGE_NANOTECH_HINT])
                        help_request(1, HELP_RECORD_NANOTECH_HURT);
                    } else if (check_scaled_vector_bsphere(ball, 255.0f) != 0) {
                        help_request(2, HELP_RECORD_NANOTECH);
                    }
                }
            }
            break;
    }
}

/* ---- Burning pieces (1510) ---- */

typedef struct BurningPieceVars {
    Vec4A vel; /* 0x00 per frame */
    Vec4A spin; /* 0x10 */
    s32 timer; /* 0x20 frames left */
    Moby *source; /* 0x24 the ship that it was a part of: it does not hit that */
} BurningPieceVars;

extern float burning_piece_gravity SDATA(burning_piece_gravity);
extern float burning_piece_drag SDATA(burning_piece_drag);
extern float burning_piece_drag_min_speed SDATA(burning_piece_drag_min_speed);
extern float frame_scale MACRO_ADDR;
extern float g_frame_time_sq MACRO_ADDR;
extern CollisionHit novalis_coll_hit;

/* The own data of the particles of spawn_drifting_glow_particle, as far as it is set here. */
typedef struct GlowParticleData {
    s32 color; /* 0x00 */
    s32 state; /* 0x04 2: fades out from max_alpha */
    s16 spin_speed; /* 0x08 */
    u8 max_alpha; /* 0x0A */
    u8 max_timer; /* 0x0B */
} GlowParticleData;

#define GLOW_FADES_OUT_FROM_MAX 2

/* KEPT: the header has the arguments in another order, and then they are loaded in another order too. */
extern void spawn_spark_particle_v(void *, void *, int, int, float, int, int) __asm__("func_L00_0026DA50");

/* A burning piece of a ship that was shot down. It flies, turns, falls, and leaves sparks and grey smoke. When it hits
   something, or after 200 ticks, it explodes; the explosion flies on the way it bounces. */
void burning_piece_update(struct Moby *moby) {
    BurningPieceVars *vars;
    int hit;
    int i;
    int spin;
    int brightness;
    int alpha;
    int grey;
    float size;
    u8 *part;
    GlowParticleData *glow;

    vars = (BurningPieceVars *)moby->pvars;
    if (random_integer_below(2)) {
        add_late_draw_callback(draw_burning_piece_glow, moby);
    }
    FastVecAdd(&moby->pos, &moby->pos, vars);
    if (absolute_float(vars->vel.x) > burning_piece_drag_min_speed * frame_scale) {
        vars->vel.x *= (burning_piece_drag - 1.0f) * frame_scale + 1.0f;
    }
    if (absolute_float(vars->vel.y) > burning_piece_drag_min_speed * frame_scale) {
        vars->vel.y *= (burning_piece_drag - 1.0f) * frame_scale + 1.0f;
    }
    if (vars->vel.z > 0.0f) {
        vars->vel.z *= (burning_piece_drag - 1.0f) * frame_scale + 1.0f;
    }
    vars->vel.z -= burning_piece_gravity * g_frame_time_sq;
    moby->rot.x = FastAddRots(moby->rot.x, vars->spin.x);
    moby->rot.y = FastAddRots(moby->rot.y, vars->spin.y);
    moby->rot.z = FastAddRots(moby->rot.z, vars->spin.z);
    /* outside of the level */
    if (moby->pos.x < 2.0f || moby->pos.x > 1021.0f || moby->pos.y < 2.0f || moby->pos.y > 1021.0f ||
        moby->pos.z < 2.0f || moby->pos.z > 1021.0f) {
        DeleteMoby(moby);
        return;
    }
    hit = coll_sphere(&moby->pos, 2.0f, 0, (void *)vars->source);
    if (fast_dec_timer(&vars->timer) || hit) {
        if (hit) {
            if (novalis_coll_hit.surface) {
                reflect_vector(vars, vars, &novalis_coll_hit.normal);
            } else {
                clear_vector(vars);
            }
        }
        spawn_explosion(moby, vars, &moby->pos, 0.0f, 0.0f, 20, 3, 4, 4.0f, 2.0f, 100000.0f, 3.0f, 0, 15.0f, 1, 1, -1,
                        0);
        DeleteMoby(moby);
        return;
    }
    size = random_float_between(0.5f, 1.5f) * 210000.0f;
    spawn_spark_particle_v(&moby->pos, novalis_zero_vec, 0x4F007FFF, 0x1FFFFFFF, size,
                           random_int_between(scale_ticks(10), scale_ticks(20)), 1);
    alpha = 0x60000000;
    for (i = 0; i < 2; i++) {
        spin = random_integer_below(6);
        if (random_integer_below(2)) {
            spin = -spin;
        }
        size = random_float_between(40000.0f, 100000.0f);
        brightness = random_int_between(48, 255);
        grey = (brightness << 8) | 0x60000000;
        part = spawn_drifting_glow_particle(&moby->pos, 0.025f, 1.0f, 1.0f, spin, novalis_zero_vec, size,
                                            brightness | ((brightness << 16) | grey));
        if (part != 0) {
            ((Particle *)part)->blend = PART_BLENDS;
            glow = (GlowParticleData *)((Particle *)part)->data;
            ((Particle *)part)->timer = scale_ticks(60);
            glow->state = GLOW_FADES_OUT_FROM_MAX;
            glow->max_alpha = alpha >> 24;
            glow->max_timer = ((Particle *)part)->timer;
        }
    }
}

/* Lets a burning piece fly off a ship, the way of `dir` but with a random speed of 0.8 to 1.2. Returns 0 when there is
   no free moby.
   Adapted from Lombyte's project (GPL-3.0) for PAL: src/overlays/l01/gameplay_vendor_00309bf8.c, FUN_L01_0030be70. */
char *spawn_burning_piece(char *src, void *dir, float scale) {
    Moby *moby;
    BurningPieceVars *vars;

    moby = CreateMoby(MOBY_CLASS_BURNING_PIECE);
    if (moby != 0) {
        vars = (BurningPieceVars *)moby->pvars;
        vars->source = (Moby *)src;
        qcopy(&moby->pos, &((Moby *)src)->pos);
        *(Vec4A *)&moby->rot = *(Vec4A *)&((Moby *)src)->rot;
        moby->state = 0;
        moby->update_dist = 255;
        moby->draw_dist = 255;
        moby->visible = 1;
        moby->scale = moby->scale * scale;
        vec_scale_to_length(&vars->vel, dir, random_float_between(0.8f, 1.2f));
        vars->spin.x = randf_sym(0.0f, DEG(0.5));
        vars->spin.y = randf_sym(DEG(3), DEG(8));
        vars->spin.z = randf_sym(0.0f, DEG(1));
        vars->timer = scale_ticks(200);
        moby_build_matrix(moby);
    }
    return moby;
}

/* ---- Effects of the cutscenes (1546) ---- */

enum CutsceneFxState { CUTSCENE_FX_STARTS = 0, CUTSCENE_FX_RUNS = 1 };

extern Vec4 novalis_crashing_ship_trail_prev_pos MACRO_ADDR; /* of the ship of scene 5, in the last frame */

/* KEPT: the header has the arguments in another order, and then they are loaded in another order too. */
extern char *spawn_splash_particle_v(float, float, void *, void *, void *) __asm__("func_L00_00272770");

/* What the cutscenes of the level need besides their animations, by scene and frame (docs/game/novalis.md has the
   list): sparks on the Infobot, a splash, the fire and the glass of the ships, and a crash. */
void level01_cutscene_effects_update(struct Moby *moby) {
    Vec4 pos_or_step;
    Vec4 drop_vel_or_pos;
    Vec4 zero_or_pos_1;
    Vec4 pos_2;
    struct Moby *ship;
    char *splash;
    Particle *spark;
    f32 angle;
    f32 speed;
    s32 i;
    s32 j;
    s32 life;
    s32 color;
    s32 spread;
    s32 step;
    s32 joint;

    switch (moby->state) {
        case CUTSCENE_FX_STARTS:
            moby->update_dist = 255;
            moby->state = CUTSCENE_FX_RUNS;
            break;
        case CUTSCENE_FX_RUNS:
            if (novalis_game_mode == GAME_MODE_CUTSCENE) {
                if (novalis_cutscene_state.scene == 1 ||
                    (novalis_cutscene_state.scene == 2 && novalis_cutscene_state.frame <= scale_ticks(148)) ||
                    novalis_cutscene_state.scene == 3 || novalis_cutscene_state.scene == 4) {
                    int target = 3; /* number of the Infobot among the actors */

                    if (novalis_cutscene_state.scene == 1 || novalis_cutscene_state.scene == 3 ||
                        novalis_cutscene_state.scene == 4) {
                        target = 3;
                    } else if (novalis_cutscene_state.scene == 2) {
                        target = 2;
                    }
                    spawn_infobot_glow(novalis_cutscene_state.mobys[target]);
                }
                /* Joint 1 of the first actor goes through water, with a bigger splash at the start. */
                if (novalis_cutscene_state.scene == 1) {
                    if (novalis_cutscene_state.frame >= scale_ticks(472) &&
                        novalis_cutscene_state.frame <= scale_ticks(537) && novalis_cutscene_state.mobys[0] != 0) {
                        moby_point_position(novalis_cutscene_state.mobys[0], 1, &pos_or_step);
                        splash = spawn_splash_particle_v(random_float_between(0.5f, 2.0f),
                                                         random_integer_below(2) ? 2.0f : -2.0f, &pos_or_step,
                                                         (char *)novalis_zero_vec, &pos_or_step.f[2]);
                        if (splash != 0) {
                            ((Particle *)splash)->timer = scale_ticks(60);
                        }
                    }
                    if (novalis_cutscene_state.scene == 1 && novalis_cutscene_state.frame == scale_ticks(472) &&
                        novalis_cutscene_state.mobys[0] != 0) {
                        moby_point_position(novalis_cutscene_state.mobys[0], 1, &pos_or_step);
                        {
                            char *burst = spawn_burst_moby(&pos_or_step, 3.0f);

                            if (burst != 0) {
                                ((Moby *)burst)->alpha = 112;
                            }
                        }
                        for (i = 0; i < 16; i++) {
                            angle = random_angle_radians();
                            speed = random_float_between(g_frame_time * 0.0f, g_frame_time * 3.0f);
                            drop_vel_or_pos.f[0] = FastCos(angle) * speed;
                            drop_vel_or_pos.f[1] = FastSin(angle) * speed;
                            drop_vel_or_pos.f[2] = random_float_between(g_frame_time * 3.0f, g_frame_time * 6.5f);
                            life = random_int_between(90, 120);
                            spawn_drop_particle(&pos_or_step, &drop_vel_or_pos, random_integer_below(2), life);
                        }
                    }
                }
                /* A ship starts: a trail of fire from six of its joints. */
                if (novalis_cutscene_state.scene == 4) {
                    ship = novalis_cutscene_state.mobys[4];
                    if (ship != 0 && ship->oclass == MOBY_CLASS_HERO_SHIP_GREEN) {
                        AddDrawCallback(render_environment_mapped_object, ship);
                        if (novalis_cutscene_state.frame >= scale_ticks(850) &&
                            novalis_cutscene_state.frame <= scale_ticks(1160)) {
                            color = 0x7F204080;
                            for (joint = 1; joint < 7; joint++) {
                                moby_point_position(ship, joint, &pos_or_step);
                                for (j = 0; j < 2; j++) {
                                    spread = random_integer_below(16);
                                    spark = spawn_drifting_glow_particle(
                                        &pos_or_step, 0.1f, 1.0f, 0.9f, random_integer_below(2) == 0 ? spread : -spread,
                                        (char *)novalis_zero_vec, 200000.0f, color);
                                    if (spark != 0) {
                                        GlowParticleData *spark_tail = (GlowParticleData *)spark->data;

                                        if (novalis_cutscene_state.frame >= scale_ticks(1100)) {
                                            spark->timer = scale_ticks(30);
                                        } else {
                                            spark->timer = scale_ticks(6);
                                        }
                                        spark->draw_range = truncate_float_to_s32(4.0f) + 64;
                                        spark_tail->state = GLOW_FADES_OUT_FROM_MAX;
                                        spark_tail->max_alpha = color >> 24;
                                        spark_tail->max_timer = spark->timer;
                                    }
                                }
                            }
                        }
                    }
                }
                /* A ship crashes in the first two seconds, with a flame behind both engines (points 1 and 2 of its
                   model). */
                if (novalis_cutscene_state.scene == 5 && novalis_cutscene_state.frame < scale_ticks(120)) {
                    ship = novalis_cutscene_state.mobys[2];
                    if (ship != 0) {
                        pos_or_step.q = 0;
                        moby_point_position(ship, 5, &drop_vel_or_pos);
                        if (novalis_cutscene_state.frame >= 2) {
                            FastVecSub(&pos_or_step, &drop_vel_or_pos, &novalis_crashing_ship_trail_prev_pos);
                            qcopy(&novalis_crashing_ship_trail_prev_pos, &drop_vel_or_pos);
                        } else {
                            qcopy(&novalis_crashing_ship_trail_prev_pos, &drop_vel_or_pos);
                        }
                        if (novalis_cutscene_state.frame == scale_ticks(118)) {
                            clear_vector(&zero_or_pos_1);
                            spawn_explosion(ship, &zero_or_pos_1, &drop_vel_or_pos, 0.0f, 0.0f, 3, 200, 200, 5.0f, 2.5f,
                                            9.0f, 1.0f, -1, 60.0f, 0, 60, -1, 0);
                            qcopy(&pos_2, &drop_vel_or_pos);
                            pos_2.f[2] = pos_2.f[2] - 1.0f;
                            spawn_explosion(ship, &zero_or_pos_1, &pos_2, 0.0f, 0.0f, 300, 2, 2, 1.0f, 0.5f, 9.0f, 1.0f,
                                            -1, 60.0f, 0, 0, -1, 0);
                        }
                        AddDrawCallback(render_environment_mapped_object, ship);
                        moby_point_position(ship, 1, &zero_or_pos_1);
                        moby_point_position(ship, 2, &pos_2);
                        FastVecSub(&zero_or_pos_1, &zero_or_pos_1, &pos_or_step);
                        FastVecSub(&pos_2, &pos_2, &pos_or_step);
                        FastVecScale(&pos_or_step, &pos_or_step, 0.25f);
                        for (step = 0; step < 4; step++) {
                            spawn_engine_flame(&zero_or_pos_1, &zero_or_pos_1, (char *)novalis_zero_vec, 150000.0f,
                                               60000.0f);
                            spawn_engine_flame(&pos_2, &pos_2, (char *)novalis_zero_vec, 150000.0f, 60000.0f);
                            FastVecAdd(&zero_or_pos_1, &zero_or_pos_1, &pos_or_step);
                            FastVecAdd(&pos_2, &pos_2, &pos_or_step);
                        }
                    }
                }
            }
            break;
    }
}

/* ---- Tall shroom (1813) ---- */

/* A high mushroom that any hit with damage breaks: some bolts and a sound, one piece that flies away, and a stump that
   stays. KEPT: without was_hit as a variable of its own, another register would be saved. */
void tall_shroom_update(Moby *moby) {
    HitMessage *hit;
    s32 was_hit;

    was_hit = 0;
    hit = (HitMessage *)MobyGetHitMessage(moby, HIT_FROM_MOBY, 0);
    switch (moby->state) {
        case SHROOM_STARTS:
            moby->state = SHROOM_STANDS;
            break;
        case SHROOM_STANDS:
            if (hit != 0 && hit->damage > 0.0f) {
                was_hit = 1;
            }
            if (was_hit) {
                moby->state = SHROOM_BREAKS;
            }
            break;
        case SHROOM_BREAKS:
            Moby_PlaySound(0, 0, moby);
            spawn_proximity_gated_bolts(moby);
            SpawnBreakFragment(moby, MOBY_CLASS_TALL_SHROOM_PIECE, &moby->pos, &moby->rot, 0, 0, 0.0f, novalis_zero_vec,
                               novalis_zero_vec, novalis_zero_vec);
            spawn_moby_from_placement(moby, MOBY_CLASS_SHROOM_STUMP);
            DeleteMoby(moby);
            break;
    }
}

/* ---- Glass that mirrors the world (1848) ---- */

#define GLASS_MESHES 5
#define GLASS_TEXTURE 40 /* for GetEffectTex */

extern f32 level01_environment_map_uv_scroll_offsets[2] MACRO_ADDR;
extern float novalis_env_map_scroll_v MACRO_ADDR;

/* Works out where in the picture of the world each corner of a mesh lies: the way from the camera to the corner is
   mirrored at its normal, and that direction is looked up as on a ball (a sphere map). */
void generate_level01_environment_map_uvs(int vertex_count, char *normals, char *verts, int unused, float *uv) {
    f32(*normal_list)[3] = (f32(*)[3])normals;
    f32(*vert_list)[3] = (f32(*)[3])verts;
    f32(*uv_pairs)[2] = (f32(*)[2])uv;
    Vec4f eye;
    Vec4f vertex_position;
    Vec4f mirrored;
    Vec4f normal;
    s32 i;
    f32 twice_length;

    for (i = 0; i < vertex_count; i++) {
        vertex_position.x = vert_list[i][0];
        vertex_position.y = vert_list[i][1];
        vertex_position.z = vert_list[i][2];
        vertex_position.w = 1.0f;
        FastVecSub(&eye, &vertex_position, novalis_camera_pos);
        vec_scale_to_length(&eye, &eye, 1.0f);
        normal.x = -normal_list[i][0];
        normal.y = -normal_list[i][1];
        normal.z = -normal_list[i][2];
        normal.w = 1.0f;
        vec_scale_to_length(&normal, &normal, 1.0f);
        FastVecScale(&mirrored, &normal, FastVecDot(&normal, &eye) * 2.0f);
        FastVecSub(&mirrored, &eye, &mirrored);
        vec_scale_to_length(&mirrored, &mirrored, 1.0f);
        mirrored.z += 1.0f;
        twice_length = FastVecLength(&mirrored) * 2.0f;
        uv_pairs[i][0] = (mirrored.x / twice_length + 0.5f) * 2.0f + level01_environment_map_uv_scroll_offsets[0];
        uv_pairs[i][1] = (mirrored.y / twice_length + 0.5f) * 2.0f + novalis_env_map_scroll_v;
    }
}

extern void generate_level01_environment_map_uvs(int n, char *normals, char *verts, int unused, float *out);

extern int level01_environment_mesh_vertex_counts[];
extern char *level01_environment_mesh_normal_addresses[];
extern char *level01_environment_mesh_position_addresses[];
extern int novalis_env_mesh_unused_args[];
extern float level01_environment_mesh_uv_scratch[];
extern int level01_environment_mesh_vertex_attribute_addresses[];

/* Draws the five meshes with a picture of the world on them, a quarter of it mixed with what is behind. */
void draw_glass_meshes(void) {
    int i;
    VU1_addGSregister(GS_REG_TEX0, GetEffectTex(GLASS_TEXTURE));
    VU1_addGSregister(GS_REG_ALPHA, GS_BLEND_MIX_FIXED | GS_BLEND_FIXED(32));
    VU1_addGSregister(GS_REG_CLAMP, GS_CLAMP_REPEAT);
    VU1_addGSregister(GS_REG_TEX1, GS_TEX1_SMOOTH);
    queue_strip_vu_state();
    for (i = GLASS_MESHES - 1; i >= 0; i--) {
        generate_level01_environment_map_uvs(level01_environment_mesh_vertex_counts[GLASS_MESHES - 1 - i],
                                             level01_environment_mesh_normal_addresses[GLASS_MESHES - 1 - i],
                                             level01_environment_mesh_position_addresses[GLASS_MESHES - 1 - i],
                                             novalis_env_mesh_unused_args[GLASS_MESHES - 1 - i],
                                             level01_environment_mesh_uv_scratch);
        draw_env_overlay_mesh(level01_environment_mesh_vertex_counts[GLASS_MESHES - 1 - i],
                              (int)level01_environment_mesh_position_addresses[GLASS_MESHES - 1 - i],
                              level01_environment_mesh_vertex_attribute_addresses[GLASS_MESHES - 1 - i],
                              level01_environment_mesh_uv_scratch, 1);
    }
}

enum GlassState { GLASS_STARTS = 0, GLASS_RUNS = 1 };

extern f32 frame_delta_time MACRO_ADDR;

/* Lets the picture on the glass drift by a fortieth of its size per second, and draws the glass.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l01/gameplay/vendor/00309bf8.c, FUN_L01_0030f208. */
void glass_update(Moby *moby) {
    f32 step;

    switch (moby->state) {
        case GLASS_STARTS:
            level01_environment_map_uv_scroll_offsets[0] = 0.0f;
            level01_environment_map_uv_scroll_offsets[1] = 0.0f;
            moby->state = GLASS_RUNS;
            break;
        case GLASS_RUNS:
            step = frame_delta_time * 0.025f;
            level01_environment_map_uv_scroll_offsets[0] += step;
            level01_environment_map_uv_scroll_offsets[1] += step;
            if (level01_environment_map_uv_scroll_offsets[0] > 1.0f) {
                level01_environment_map_uv_scroll_offsets[0] -= 1.0f;
            }
            if (level01_environment_map_uv_scroll_offsets[0] < -1.0f) {
                level01_environment_map_uv_scroll_offsets[0] += 1.0f;
            }
            if (level01_environment_map_uv_scroll_offsets[1] > 1.0f) {
                level01_environment_map_uv_scroll_offsets[1] -= 1.0f;
            }
            if (level01_environment_map_uv_scroll_offsets[1] < -1.0f) {
                level01_environment_map_uv_scroll_offsets[1] += 1.0f;
            }
            AddDrawCallback(draw_glass_meshes, moby);
            break;
    }
}
