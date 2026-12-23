/* Mobys of Kerwan (level 3), some of which other levels use too: the helicopter of the Blargs with its spark (classes
   BLARG_HELICOPTER_631 and 848), the spawner of enemies with its ball (SPAWNER_455, BOMB_545), a statue, a garage door,
   Fred, Captain Qwark on Rilgar, a grid with an animated texture, and a camera at a fixed place that turns to the hero.
   Starts at 0x00292AC0.

   In this file, in order:
     Grid with an animated texture: draw_textured_grid
     Spawner: sample_random_transformed_point
     Enemies on the train: is_rocket_robot_hidden
     Helicopter of the Blargs: blarg_helicopter_update
     Statue: statue_update
     Spark of the helicopters: helicopter_spark_update
     People: attach_shared_manipulator_to_matching_class_moby
     Sea of Kerwan (994): kerwan_ocean_update
     Garage door: garage_door_update */
#include "common.h"
#include "structs/hit_message.h"
#include "include_asm.h"
#include "structs/hero.h"
#include "structs/moby.h"
#include "structs/camera.h"
#include "overlays/shared/camera_switch_and_update.h"
#include "overlays/shared/moby_ground_collision.h"
#include "overlays/shared/nanotech_ball_and_suck_cannon.h"
#include "asm_functions/level_02.h"
#include "asm_functions/shared_levels.h"
#include "game/math/fastfunc.h"
#include "game/moby/mobyutil.h"
#include "overlays/shared/sound_playback.h"
#include "enums/moby_class.h"
#include "asm_functions/executable.h"
#include "game/moby/mobyfunc.h"
#include "overlays/shared/moby_path_and_manipulators.h"
#include "game/render/draw.h"
#include "game/audio/sound.h"
#include "overlays/shared/effect_particle_updates.h"
#include "overlays/shared/moby_frame_packet.h"
#include "game/system/stub.h"
#include "overlays/shared/npc_dialog_and_pad_history.h"
#include "overlays/shared/move_control_and_clear_path.h"
#include "callees.h"
#include "game/audio/music.h"
#include "overlays/shared/trespasser_pad_and_background_ships.h"
#include "overlays/shared/radial_particle_burst.h"
#include "overlays/shared/type_31_particle.h"
#include "overlays/shared/moby_drops_and_death.h"
#include "overlays/shared/frame_counts.h"
#include "overlays/shared/textured_grid.h"
#include "core/libc/printf_rand.h"
#include "enums/ground_type.h"
#include "enums/cheat.h"
#include "enums/game_mode.h"
#include "structs/color_fade.h"
#include "structs/collision.h"
#include "structs/cutscene.h"
#include "structs/hit_response.h"
#include "structs/joint_turn.h"
#include "structs/manipulator.h"
#include "structs/path.h"
#include "structs/suck_record.h"
#include "structs/target_info.h"
#include "structs/target_lock.h"
extern Hero g_hero;
extern char voice_pool[];

/* voice_pool: rows of 112 bytes, whose fields are counted from the start of the table */
#define VOICE_SIZE 112
#define VOICE_POOL_STATE 116 /* not 0: it plays */
#define VOICE_POOL_OWNER 136 /* the moby */
/* KEPT: no brackets around them: with brackets the compiler makes one test of the two. */
#define MOBY_IS_GONE(moby) (moby)->state == MOBY_FREE || (moby)->state == MOBY_DELETED
#define MOBY_IS_THERE(moby) (moby)->state != MOBY_FREE && (moby)->state != MOBY_DELETED

/* Moby.pvars of a ring of the trail of a ship (TrailRingVars in l03_kerwan/train_locomotive.c, which makes it) */
struct ParentFollowEffectVars {
    Moby *parent; /* 0x00 */
    s32 color_start; /* 0x04: colour at full timer */
    s32 color_end; /* 0x08: colour when the timer runs out */
    s16 duration; /* 0x0C: full timer */
    s16 timer; /* 0x0E: frames left */
    f32 offset; /* 0x10: how far behind the parent */
    f32 offset_step; /* 0x14: added to offset each frame */
};

/* Moby.pvars of the ball that a spawner throws */
struct BouncingBombVars {
    Vec4A velocity; /* 0x00 per frame */
    Moby *owner; /* 0x10: the spawner */
    s16 life_timer; /* 0x14 frames */
    s16 angle; /* 0x16: from SpawnerVars.ball_angle; nothing here reads it */
    Moby *child; /* 0x18: the enemy that came out of it, 0 when none */
    s32 flags; /* 0x1C: SPAWNER_* of the spawner */
    s32 bounce_timer; /* 0x20: frames until it may sound again */
};

/* Moby.pvars of the spark, as its spawn function fills them in: HelicopterSparkVars, with the height as w */
struct HomingSparkVars {
    Vec3f velocity; /* 0x00 */
    f32 height; /* 0x0C */
    s32 helicopter; /* 0x10 */
    s32 timer; /* 0x14 */
    s32 side; /* 0x18 */
};

/* Moby.pvars of a piece that falls and fades */
struct FallingMobyVars {
    Vec3f velocity; /* 0x00 per frame */
    u8 pad_0C[4];
    Vec3f spin; /* 0x10: per frame */
    u8 pad_1C[4];
    s32 fade_total; /* 0x20: how long it takes to fade, in frames */
    s32 fade_timer; /* 0x24: frames left */
};

/* ---- Grid with an animated texture ---- */

extern char textured_grid_scratchpad_index_table[];

/* Draws a TexturedGrid as many small tiles: the sea of Rilgar and a surface of Gaspar. A table goes to the scratchpad
   first. */
void draw_textured_grid(char *grid) {
    build_interpolated_dma_packet(grid);
    write_spr_dma_channel(textured_grid_scratchpad_index_table, (SCRATCHPAD + 0x2800), 248);
    textured_grid_transform_cells(grid);
    textured_grid_build_gif_packet(grid);
    restore_view_after_textured_grid(grid);
}
LINKER_REMNANT("asm/overlays", func_L03_00292B18);
extern float g_frame_time MACRO_ADDR;
extern float frame_scale MACRO_ADDR;

extern int truncate_float_to_s32(float);

/* A ring of the trail of a ship (MOBY_CLASS_SHIP_TRAIL_RING, Kerwan), turned like the ship: falls back more and more,
   turns 300 degrees per second, grows by 2% in each frame (at 60 Hz) and goes from one colour to another while it
   fades. */
void parent_following_effect_update(Moby *moby) {
    struct ParentFollowEffectVars *vars = (struct ParentFollowEffectVars *)moby->pvars;
    float ratio;
    float offset;
    int color;
    int green;
    int blue;
    if (FastDecTimer(&vars->timer)) {
        DeleteMoby(moby);
        return;
    }
    moby->rot.y = vars->parent->rot.y;
    moby->rot.z = vars->parent->rot.z;
    /* ShipVars.trail_pos */
    qcopy(&moby->pos, vars->parent->pvars + 0xF0);
    offset = vars->offset + vars->offset_step;
    vars->offset = offset;
    AddSphericalOffset(&moby->pos, &moby->pos, -offset, moby->rot.z, moby->rot.y);
    moby->rot.x = FastAddRots(moby->rot.x, g_frame_time * DEG(300));
    ratio = IntToFloat(vars->timer);
    ratio = ratio / IntToFloat(vars->duration);
    color = FastTweenColor(vars->color_end, vars->color_start, ratio);
    blue = (color >> 16) & 0xFF;
    green = (color >> 8) & 0xFF;
    set_moby_color(moby, color & 0xFF, green, blue);
    moby->alpha = truncate_float_to_s32(ratio * 128.0f);
    moby->scale = moby->scale * (frame_scale * 0.019999981f + 1.0f);
}
extern char *kerwan_cuboids MACRO_ADDR;

/* ---- Spawner ---- */

/* A random place in a cuboid of the level. Returns 1 without one when the number is -1. */
int sample_random_transformed_point(int cuboid, float *out) {
    char *mat;
    if (cuboid != -1) {
        mat = kerwan_cuboids + cuboid * 128;
        out[0] = random_float_between(-1.0f, 1.0f);
        out[1] = random_float_between(-1.0f, 1.0f);
        out[2] = random_float_between(-1.0f, 1.0f);
        transform_vector_by_basis(out, out, mat);
        FastVecAdd(out, out, mat + 48); /* its middle */
        return 0;
    }
    return 1;
}
typedef int Q_2c0028 __attribute__((mode(TI)));
extern char *kerwan_mobys MACRO_ADDR;
extern char *kerwan_updated_mobys MACRO_ADDR;
extern int kerwan_frame_count MACRO_ADDR;
extern char spawner_spawn_failure_format[];

/* SpawnerVars.options */
#define SPAWNER_CHILD_GROWS 0x2 /* the enemy is a tenth of its size when it comes out of the ball */
#define SPAWNER_BALL_GROWS_IT 0x4 /* and the ball makes it grow */
#define SPAWNER_RANDOM_RANGE \
    0x8 /* around it or to the hero: a random distance. To a landing place: only the speed is random */

/* SpawnerVars.wakes_by: when it throws. Whatever this says, the hero first has to come within wake_range once. */
enum SpawnerWakes {
    SPAWNER_WAKES_NEAR = 0, /* the hero is within wake_range */
    SPAWNER_WAKES_IN_VOLUME = 1,
    SPAWNER_WAKES_BY_EITHER = 2 /* in wake_volume or within throw_range */
};

/* SpawnerVars.aims_at: where the balls land */
enum SpawnerAim {
    SPAWNER_AROUND = 0, /* in a ring around it, half as far away as the hero */
    SPAWNER_TO_HERO = 1, /* half way to the hero */
    SPAWNER_BY_DISTANCE = 2, /* in the first landing place that is free (see the BUG in the case) */
    SPAWNER_RANDOM = 3, /* in one of the landing places */
    SPAWNER_IN_TURN = 4, /* in the next one */
    SPAWNER_AIM_5 = 5 /* chooses no place, as every other number */
};

/* Moby.state of a spawner. It throws in all states from SPAWNER_THROWS_2 to SPAWNER_THROWS_7; the code treats them the
   same. */
enum SpawnerState {
    SPAWNER_STARTS = 0,
    SPAWNER_SLEEPS = 1,
    SPAWNER_THROWS_2 = 2,
    SPAWNER_THROWS_3 = 3,
    SPAWNER_THROWS_4 = 4,
    SPAWNER_THROWS_5 = 5,
    SPAWNER_THROWS_6 = 6,
    SPAWNER_THROWS_7 = 7,
    SPAWNER_BREAKS = 8,
    SPAWNER_STATE_9 = 9 /* sleeps; nothing sets it */
};

#define SPAWNER_CHILDREN 18
#define SPAWNER_LANDINGS 4

/* Moby.pvars of a spawner */
typedef struct SpawnerVars {
    u8 pad_00[32];
    MobyTargetInfo info; /* 0x20 */
    ColorFade color_fade; /* 0x60 */
    char explosion_pos[18]; /* 0x70: goes to spawn_explosion, which does not use it */
    u8 wakes_by; /* 0x82: enum SpawnerWakes */
    u8 options; /* 0x83: SPAWNER_* */
    u8 start_kind; /* 0x84: chooses its state when it wakes; with 6 or more it never does */
    u8 aims_at; /* 0x85: enum SpawnerAim */
    u8 count; /* 0x86: its enemies that live, and all balls of the level */
    u8 max_count; /* 0x87 */
    s16 timer; /* 0x88: frames until the next ball */
    s16 wait_ticks; /* 0x8A: between two balls; 0: all at once, when none of the last ones is left */
    s16 ball_angle; /* 0x8C: goes to BouncingBombVars.angle */
    u8 pad_8E[2];
    f32 throw_range; /* 0x90 */
    u8 pad_94[8];
    f32 wake_range; /* 0x9C */
    s32 landings[SPAWNER_LANDINGS]; /* 0xA0: cuboids, -1 none */
    u8 pad_B0[32];
    s32 wake_volume; /* 0xD0: cuboid, -1 none */
    u8 pad_D4[8];
    f32 gravity; /* 0xDC: of the arc that it works out, per second per second */
    u8 pad_E0[4];
    f32 throw_speed; /* 0xE4: part of the way that the ball flies in a frame, at 60 Hz */
    s32 children[SPAWNER_CHILDREN]; /* 0xE8: numbers of mobys, -1 none */
} SpawnerVars;

/* Brings back one of the enemies of a spawner that is dead, at a place: the first one of a class (-1: of any). It
   starts again like new, with full health, and with bolts that are taken from the share of the spawner. Also counts the
   enemies of the spawner that live, and all balls. Returns 0 when none is free. */
char *revive_spawner_pooled_child(char *spawner, float *at, int oclass) {
    Vec4f pos;
    float *spawn_position_source;
    struct Moby *spawner_moby;
    SpawnerVars *spawner_data;
    struct Moby *current_moby;
    struct Moby *spawned;
    MobyClass *spawned_moby_class;
    SuckRecord *suck_record;
    MobyTargetInfo *info;
    s32 got;
    s32 i;
    s32 pooled_child_moby_index;
    u16 flags;

    *(Q_2c0028 *)&pos = *(Q_2c0028 *)at;
    spawn_position_source = &pos.x;
    spawner_moby = (struct Moby *)spawner;
    if (spawner == 0 || (spawner_data = (SpawnerVars *)spawner_moby->pvars) == 0)
        return 0;
    spawner_data->count = 0;
    got = 0;
    spawned = 0;
    for (i = 0; i < SPAWNER_CHILDREN; i++) {
        pooled_child_moby_index = spawner_data->children[i];
        if (pooled_child_moby_index == -1)
            continue;
        current_moby = (struct Moby *)kerwan_mobys + pooled_child_moby_index;
        if (current_moby != 0 && MOBY_IS_THERE(current_moby)) {
            spawner_data->count++;
            continue;
        }
        if (oclass != -1 && oclass != current_moby->oclass)
            continue;
        if (got)
            continue;
        got = 1;
        spawner_data->count++;
        qcopy(&current_moby->pos, spawn_position_source);
        *(s32 *)&current_moby->pos.w = 0;
        current_moby->state = 0;
        current_moby->command = 0;
        spawned_moby_class = current_moby->pclass;
        flags = spawned_moby_class->flags;
        current_moby->flags = flags;
        current_moby->scale = spawned_moby_class->scale;
        current_moby->update_dist = spawner_moby->update_dist;
        current_moby->draw_dist = spawner_moby->draw_dist;
        current_moby->visible = got;
        if (spawned_moby_class->glow_color != 0) {
            current_moby->flags = flags | MOBY_GLOWS;
        }
        if (current_moby->pclass->has_shadow != 0) {
            current_moby->flags |= MOBY_HAS_SHADOW;
        }
        current_moby->bounds_frame = 255;
        current_moby->occlusion = 0x7F80;
        current_moby->lod_dist = 255;
        current_moby->hit_slot = MOBY_NO_HIT;
        if (spawner_data->options & SPAWNER_CHILD_GROWS) {
            current_moby->scale = current_moby->pclass->scale * 0.1f;
        }
        MobySetAnimation(current_moby, 0, 0);
        suck_record = (SuckRecord *)get_moby_suck_cannon_record(current_moby);
        if (suck_record != 0) {
            suck_record->life = 0;
            suck_record->state = 0;
            *(s32 *)&suck_record->progress = 0;
        }
        /* Its bolts come out of what the spawner has left; one is always there. */
        if (spawner_moby->bolts < current_moby->bolts) {
            current_moby->bolts = spawner_moby->bolts;
        }
        if (current_moby->bolts <= 0) {
            current_moby->bolts = got;
        }
        spawner_moby->bolts -= current_moby->bolts;
        if (spawner_moby->bolts < 0) {
            spawner_moby->bolts = got;
        }
        current_moby->collision = current_moby->pclass->collision;
        copy_hero_light(current_moby);
        moby_build_matrix(current_moby);
        spawned = current_moby;
        info = (MobyTargetInfo *)get_moby_target_info_lvl(spawned);
        if (info != 0) {
            *(s32 *)&info->unk_34 = 0;
            *(s32 *)&info->unk_30 = 0;
            info->health = info->max_health;
        }
    }
    for (current_moby = (struct Moby *)kerwan_updated_mobys; current_moby != 0; current_moby = current_moby->next) {
        if (current_moby->oclass == MOBY_CLASS_SPAWNER_BALL && MOBY_IS_THERE(current_moby)) {
            spawner_data->count++;
        }
    }
    if (spawned == 0) {
        STUB_printf(spawner_spawn_failure_format, kerwan_frame_count, *(s16 *)&spawner_moby->save_id,
                    spawner_moby->oclass);
    }
    return (char *)spawned;
}
extern void libc_memset(void *, int, int);

extern char *spawn_spawner_ball(char *owner, float *pos, float *dir, short ang, int arg);

extern char kerwan_camera_pos[];

extern float kerwan_zero_vec[] MACRO_ADDR;
extern float g_frame_time_sq MACRO_ADDR;

/* Spawner: one frame. When the hero comes near (SpawnerVars.wakes_by) it throws balls, and out of each comes an enemy,
   as long as there are less than max_count. It can be destroyed: then it breaks into three pieces. */
void bomb_spawner_update(Moby *moby) {
    int used[4];
    Vec4A muzzle;
    Vec4A way;
    Vec4A goal;
    Vec4A place;
    Vec4A random_place;
    int hit_result;
    SpawnerVars *d;
    HitMessage *hit;
    int *ids;
    int i;
    int is_near;
    int in_throw_range;
    int timer_over;
    int spawn;
    int in_volume;
    int has_room;
    int is_awake;
    float dist;
    float h;
    int kids = SPAWNER_CHILDREN;

    if (moby == 0)
        return;
    /* How many of its enemies and balls there are, and whether the hero is near enough to throw. */
    d = (SpawnerVars *)moby->pvars;
    if (moby->visible != 0 && fast_vec_dist(&moby->pos, kerwan_camera_pos) < 28.0f) {
        set_ground_height_band(moby);
        moby->shadow_range = 22;
    }
    if (d == 0)
        return;
    ids = d->children;
    d->count = 0;
    for (i = 0; i < kids; i++) {
        Moby *o;
        int id = ids[i];
        if (id == -1)
            continue;
        o = (Moby *)(kerwan_mobys + (id << 8));
        if (o != 0 && MOBY_IS_THERE(o)) {
            d->count++;
        }
    }
    /* The balls count too, whoever threw them. */
    {
        Moby *o;
        for (o = (Moby *)kerwan_updated_mobys; o != 0; o = o->next) {
            if (o->oclass == MOBY_CLASS_SPAWNER_BALL && MOBY_IS_THERE(o)) {
                d->count++;
            }
        }
    }
    dist = vec_distance_xy(&moby->pos, &g_hero.motion.pos);
    is_near = dist < d->wake_range;
    in_throw_range = dist < d->throw_range;
    spawn = 0;
    timer_over = FastDecTimer(&d->timer) != 0;
    in_volume = 0;
    has_room = d->count < d->max_count;
    if (d->wake_volume != -1) {
        in_volume = is_point_in_cuboid(&g_hero.motion.pos, d->wake_volume) != 0;
    }
    is_awake = in_volume | in_throw_range;
    switch (d->wakes_by) {
        case SPAWNER_WAKES_NEAR:
            is_awake = is_near;
            break;
        case SPAWNER_WAKES_IN_VOLUME:
            is_awake = in_volume;
            break;
        case SPAWNER_WAKES_BY_EITHER:
            break;
    }
    /* Without a time between the balls it waits until all are gone. */
    if (d->wait_ticks == 0 && d->count != 0) {
        has_room = 0;
    }
    /* Hits. The last one breaks it. */
    hit = (HitMessage *)MobyGetHitMessage(moby, HIT_FROM_SUCK_CANNON | HIT_STRONG | HIT_FROM_HERO, 0);
    ComputeHitResponse(moby, hit, &d->info, 0, &hit_result, 0, 0, 4);
    if (hit_result >= HIT_RESULT_HIT) {
        float t = d->info.health - hit->damage;
        d->info.health = t;
        if (t > 0.0f) {
            d->color_fade.color[0] = 90;
            StartColorFade(moby, &d->color_fade);
        } else {
            SetDeathBits(moby, 0, -1);
            moby->state = SPAWNER_BREAKS;
            d->color_fade.color[0] = 120;
            StartColorFade(moby, &d->color_fade);
        }
    }
    moby->hit_slot = MOBY_NO_HIT;
    switch (moby->state) {
        /* Once. */
        case SPAWNER_STARTS: {
            int k;
            /* The enemies that were placed with it wait as dead ones until it throws them. */
            for (k = 0; k < kids; k++) {
                Moby *o;
                int id = ids[k];
                if (id == -1)
                    continue;
                o = (Moby *)(kerwan_mobys + (id << 8));
                if (o != 0 && MOBY_IS_THERE(o)) {
                    DeleteMoby(o);
                }
            }
            moby->flags |= MOBY_IS_TARGET;
            d->info.look_height = 3;
            d->info.look_range = 8;
            d->info.wrench_sound = 0;
            moby->state = SPAWNER_SLEEPS;
            break;
        }
        /* Until the hero is within wake_range. start_kind says which of the six states is next; they all do the
           same. */
        case SPAWNER_SLEEPS:
            if (is_near) {
                switch (d->start_kind) {
                    case 0:
                        moby->state = SPAWNER_THROWS_2;
                        break;
                    case 1:
                        moby->state = SPAWNER_THROWS_3;
                        break;
                    case 2:
                        moby->state = SPAWNER_THROWS_7;
                        break;
                    case 3:
                        moby->state = SPAWNER_THROWS_2;
                        break;
                    case 4:
                        moby->state = SPAWNER_THROWS_5;
                        break;
                    case 5:
                        moby->state = SPAWNER_THROWS_5;
                        break;
                    case 6:
                    default:
                        moby->state = SPAWNER_SLEEPS;
                        break;
                }
            }
            break;
        /* From here to SPAWNER_THROWS_7 it throws, as the part below says. */
        case SPAWNER_THROWS_2:
            spawn = 1;
            break;
        case SPAWNER_THROWS_3:
            spawn = 1;
            break;
        case SPAWNER_THROWS_4:
            spawn = 1;
            break;
        case SPAWNER_THROWS_5:
            spawn = 1;
            break;
        case SPAWNER_THROWS_6:
            spawn = 1;
            break;
        case SPAWNER_THROWS_7:
            spawn = 1;
            break;
        /* Explodes and leaves its three pieces. */
        case SPAWNER_BREAKS: {
            float zero;
            float *still;
            Vec4A *rot;
            zero = 0.0f;
            still = kerwan_zero_vec;
            spawn_explosion(moby, d->explosion_pos, 0, 0.0f, 0.0f, 30, 8, 20, 8.0f, 4.0f, 18.0f, 1.0f, 1, 15.0f, 1, 1,
                            -1, 0);
            rot = (Vec4A *)&moby->rot;
            SpawnBreakFragment(moby, MOBY_CLASS_SPAWNER_PIECE_1733, &moby->pos, rot, 0, 0, zero, still, still, still);
            SpawnBreakFragment(moby, MOBY_CLASS_SPAWNER_PIECE_1734, &moby->pos, rot, 0, 0, zero, still, still, still);
            SpawnBreakFragment(moby, MOBY_CLASS_SPAWNER_PIECE_1735, &moby->pos, rot, 0, 0, zero, still, still, still);
            DeleteMoby(moby);
            return;
        }
        case SPAWNER_STATE_9:
        default:
            moby->state = SPAWNER_SLEEPS;
            break;
    }
    /* Throws: one ball when there is a time between them, else as many as may be there. */
    if (spawn && is_awake && timer_over && has_room) {
        int *u = used;
        libc_memset(u, 0, 16);
        while (d->wait_ticks == 0 ? d->count < d->max_count : d->timer == 0) {
            moby_point_position(moby, 0, &muzzle);
            switch (d->aims_at) {
                case SPAWNER_AROUND: {
                    float ang;
                    float range;
                    ang = normalize_angle(IntToFloat(d->count) * 2.0f * DEG(180) / IntToFloat(d->max_count + 1) -
                                          DEG(180));
                    range = vec_distance_xy(&moby->pos, &g_hero.motion.pos) * 0.5f;
                    if (d->options & SPAWNER_RANDOM_RANGE) {
                        range = random_float_between(range, 3.0f);
                    }
                    if (range < 3.0f) {
                        range = 3.0f;
                    }
                    way.x = FastCos(ang) * range;
                    way.y = FastSin(ang) * range;
                    way.z = 0.0f;
                    clamp_vec_length(&way, &way, d->throw_range);
                    FastVecAdd(&goal, &muzzle, &way);
                    h = probe_ground_height(&goal, 0, 0.5f);
                    if (h != 0.0f) {
                        goal.z = h;
                    }
                    break;
                }
                case SPAWNER_TO_HERO: {
                    float len;
                    FastVecSub(&way, &g_hero.motion.pos, &muzzle);
                    way.z = 0.0f;
                    FastVecScale(&way, &way, 0.5f);
                    len = FastVecLength(&way);
                    if (d->options & SPAWNER_RANDOM_RANGE) {
                        vec_scale_to_length(&way, &way, random_float_between(len, 3.0f));
                    }
                    if (FastVecLength(&way) < 3.0f) {
                        vec_scale_to_length(&way, &way, 3.0f);
                    }
                    clamp_vec_length(&way, &way, d->throw_range);
                    FastVecAdd(&goal, &muzzle, &way);
                    h = probe_ground_height(&goal, 0, 0.5f);
                    if (h != 0.0f) {
                        goal.z = h;
                    }
                    break;
                }
                case SPAWNER_BY_DISTANCE: {
                    /* BUG: this measures from the spawner to the hero, not from the place, so it is the same for all
                       and the first free place always wins. */
                    float best = 100000.0f;
                    int bi = -1;
                    int j;
                    float len;
                    for (j = 0; j < SPAWNER_LANDINGS; j++) {
                        float dd;
                        if (used[j] == 1)
                            continue;
                        if (sample_random_transformed_point(d->landings[j], (float *)&random_place) != 0)
                            continue;
                        dd = vec_distance_xy(&moby->pos, &g_hero.motion.pos);
                        if (dd < best) {
                            qcopy(&place, &random_place);
                            best = dd;
                            bi = j;
                        }
                    }
                    if (bi != -1) {
                        used[bi] = 1;
                    }
                    FastVecSub(&way, &place, &muzzle);
                    len = FastVecLength(&way);
                    if (d->options & SPAWNER_RANDOM_RANGE) {
                        vec_scale_to_length(&way, &way, random_float_between(len, 3.0f));
                    }
                    qcopy(&goal, &place);
                    break;
                }
                case SPAWNER_RANDOM: {
                    int *p = d->landings;
                    int n = 0;
                    int k;
                    int c;
                    int j;
                    float len;
                    for (c = 0; c < SPAWNER_LANDINGS; c++) {
                        if (p[c] != -1)
                            n++;
                    }
                    k = rand() % n + 1;
                    for (j = 0; j < SPAWNER_LANDINGS; j++) {
                        if (p[j] != -1)
                            k--;
                        if (k != 0)
                            continue;
                        if (sample_random_transformed_point(p[j], (float *)&place) != 0)
                            continue;
                        break;
                    }
                    FastVecSub(&way, &place, &muzzle);
                    len = FastVecLength(&way);
                    if (d->options & SPAWNER_RANDOM_RANGE) {
                        vec_scale_to_length(&way, &way, random_float_between(len, 3.0f));
                    }
                    qcopy(&goal, &place);
                    break;
                }
                case SPAWNER_IN_TURN: {
                    int *p = d->landings;
                    int cnt = d->count;
                    int n = 0;
                    int k;
                    int c;
                    int j;
                    float len;
                    for (c = 0; c < SPAWNER_LANDINGS; c++) {
                        if (p[c] != -1)
                            n++;
                    }
                    k = cnt % n + 1;
                    for (j = 0; j < SPAWNER_LANDINGS; j++) {
                        if (p[j] != -1)
                            k--;
                        if (k != 0)
                            continue;
                        if (sample_random_transformed_point(p[j], (float *)&place) != 0)
                            continue;
                        break;
                    }
                    FastVecSub(&way, &place, &muzzle);
                    len = FastVecLength(&way);
                    if (d->options & SPAWNER_RANDOM_RANGE) {
                        vec_scale_to_length(&way, &way, random_float_between(len, 3.0f));
                    }
                    qcopy(&goal, &place);
                    break;
                }
                case SPAWNER_AIM_5:
                    break;
            }
            {
                float speed;
                Moby *ball;
                /* `way` becomes the velocity: over the ground, and the rise that brings the ball there. */
                speed = FastVecLength(&way) * (d->throw_speed * frame_scale);
                way.z = 0.0f;
                vec_scale_to_length(&way, &way, speed);
                vec_scale_to_length(&place, &way, 0.05f);
                add_random_offset_to_vector_xyz((float *)&place, 0.025f);
                add_vectors(&random_place, &place, &muzzle);
                way.z = get_jump_rise_speed(&place, &goal, 0, speed, -(d->gravity * g_frame_time_sq));
                ball = spawn_spawner_ball((char *)moby, (float *)&place, (float *)&way, d->ball_angle, d->options);
                if (ball != 0) {
                    ball->update_dist = 255;
                }
                d->timer = scale_ticks(d->wait_ticks);
                d->count++;
            }
        }
    }
    StepColorFade(moby, &d->color_fade);
}

/* Makes a ball of a spawner, a thousandth of its size at first. `options` are SpawnerVars.options. */
char *spawn_spawner_ball(char *owner, float *pos, float *velocity, short angle, int options) {
    Moby *m;
    struct BouncingBombVars *d;
    m = (Moby *)CreateMoby(MOBY_CLASS_SPAWNER_BALL);
    if (m != 0) {
        d = (struct BouncingBombVars *)m->pvars;
        d->owner = (Moby *)owner;
        qcopy(&m->pos, pos);
        qcopy(&d->velocity, velocity);
        m->rot.x = random_float_between(-DEG(180), DEG(180));
        m->rot.y = random_float_between(-DEG(180), DEG(180));
        *(int *)&d->child = 0;
        d->life_timer = scale_ticks(500);
        d->angle = angle;
        m->update_dist = d->owner->update_dist;
        *(unsigned short *)&m->draw_dist = *(unsigned short *)&d->owner->draw_dist;
        m->visible = 1;
        m->state = 0;
        m->scale = m->pclass->scale * 0.001f;
        d->flags = options;
        d->bounce_timer = 0;
        moby_build_matrix(m);
    }
    return (char *)m;
}

extern CollisionHit kerwan_coll_hit;

/* Moby.state of the ball of a spawner */
enum SpawnerBallState { BALL_FLIES = 0, BALL_OPENS = 1, BALL_SHRINKS = 2 };

/* The ball of a spawner: one frame. It grows to its size, flies, and bounces off walls and off other things. When it
   lies still on the ground it opens: an enemy of the spawner stands there, and the ball shrinks away. One that has
   flown for 500 ticks (scaled) goes without an enemy. While it flies it keeps away from the mobys within 1.8, measured
   over the ground. */
void spawner_ball_update(Moby *moby) {
    struct BouncingBombVars *d;
    char *pos;
    Moby *o;
    Moby *child;
    float from[4];
    float t[4];
    float away[4];
    float value;
    float part;
    float scale;
    float rate;
    int own_disable, owner_disable, own_collision, owner_collision;

    if (moby == 0)
        return;
    d = (struct BouncingBombVars *)moby->pvars;
    if (d == 0)
        return;
    fast_dec_timer(&d->bounce_timer);
    pos = (char *)&moby->pos;
    qcopy(from, pos);
    switch (moby->state) {
        case BALL_FLIES: {
            moby->scale += (moby->pclass->scale - moby->scale) * (frame_scale * 0.05f);
            FastVecAdd(pos, pos, &d->velocity);
            vec_scale_to_length(t, &d->velocity, 0.2f);
            FastVecAdd(t, t, pos);
            /* The test of its way must not find the ball itself or the spawner. */
            own_disable = moby->collision_disable;
            own_collision = (int)moby->collision;
            owner_disable = d->owner->collision_disable;
            owner_collision = d->owner->collision;
            moby->collision_disable = -1;
            d->owner->collision_disable = -1;
            moby->collision = 0;
            d->owner->collision = 0;
            if (coll_line(from, t, COLL_MOVES, moby, 0)) {
                FastVecSub(t, &kerwan_coll_hit.point, t);
                vec_scale_to_length(t, t, 0.215f);
                FastVecAdd(pos, pos, t);
                /* Off the level at half speed on flat ground, until it is slow; off mobys faster; other balls only
                   change how fast it falls. */
                if (kerwan_coll_hit.moby == 0) {
                    reflect_vector(&d->velocity, &d->velocity, &kerwan_coll_hit.normal);
                    value = vector_length_xy(&kerwan_coll_hit.normal);
                    if (fast_atan2(kerwan_coll_hit.normal.f[2], value) < DEG(40)) {
                        if (CollType() == GROUND_NONE) {
                            FastVecScale(&d->velocity, &d->velocity, 0.5f);
                            if (FastVecLength(&d->velocity) < 0.025f)
                                moby->state = BALL_OPENS;
                        }
                    }
                } else if (((Moby *)kerwan_coll_hit.moby)->oclass != MOBY_CLASS_SPAWNER_BALL) {
                    reflect_vector(&d->velocity, &d->velocity, &kerwan_coll_hit.normal);
                    value = vector_length_xy(&kerwan_coll_hit.normal);
                    if (fast_atan2(kerwan_coll_hit.normal.f[2], value) < DEG(40)) {
                        if (CollType() == GROUND_NONE) {
                            FastVecScale(&d->velocity, &d->velocity, 1.2f);
                        }
                    }
                } else {
                    value = random_float_between(0.9f, 1.1f);
                    d->velocity.z *= value;
                }
                if (d->bounce_timer == 0) {
                    Moby_PlaySound(0, 0, moby);
                    d->bounce_timer = 12;
                }
            }
            if (coll_sphere(&moby->pos, 0.2f, COLL_MOVES, moby)) {
                FastVecSub(t, &kerwan_coll_hit.point, &kerwan_coll_hit.pushed);
                vec_scale_to_length(t, t, 0.015f);
                FastVecAdd(&moby->pos, &kerwan_coll_hit.pushed, t);
                /* Off the level at half speed on flat ground, until it is slow; off mobys faster; other balls only
                   change how fast it falls. */
                if (kerwan_coll_hit.moby == 0) {
                    reflect_vector(&d->velocity, &d->velocity, &kerwan_coll_hit.normal);
                    value = vector_length_xy(&kerwan_coll_hit.normal);
                    if (fast_atan2(kerwan_coll_hit.normal.f[2], value) < DEG(40)) {
                        if (CollType() == GROUND_NONE) {
                            FastVecScale(&d->velocity, &d->velocity, 0.5f);
                            if (FastVecLength(&d->velocity) < 0.025f)
                                moby->state = BALL_OPENS;
                        }
                    }
                } else if (((Moby *)kerwan_coll_hit.moby)->oclass != MOBY_CLASS_SPAWNER_BALL) {
                    reflect_vector(&d->velocity, &d->velocity, &kerwan_coll_hit.normal);
                    value = vector_length_xy(&kerwan_coll_hit.normal);
                    if (fast_atan2(kerwan_coll_hit.normal.f[2], value) < DEG(40)) {
                        if (CollType() == GROUND_NONE) {
                            FastVecScale(&d->velocity, &d->velocity, 1.2f);
                        }
                    }
                } else {
                    value = random_float_between(0.9f, 1.1f);
                    d->velocity.z *= value;
                }
                if (d->bounce_timer == 0) {
                    Moby_PlaySound(0, 0, moby);
                    d->bounce_timer = 12;
                }
            }
            for (o = (Moby *)kerwan_updated_mobys; o != 0; o = o->next) {
                float len;
                if (o == moby || o == 0 || MOBY_IS_GONE(o))
                    continue;
                FastVecSub(away, &moby->pos, &o->pos);
                away[2] = 0.0f;
                len = FastVecLength(away);
                if (len < 1.8f) {
                    FastVecScale(away, away, (1.8f - len) * (frame_scale * -0.5f + 1.0f));
                    FastVecAdd(&moby->pos, &moby->pos, away);
                }
            }
            if (FastDecTimer(&d->life_timer))
                moby->state = BALL_SHRINKS;
            /* BUG: the speed itself goes into the angles in each frame. So the turn below does not add up, and the ball
               hardly turns. */
            moby->rot.x = normalize_angle(d->velocity.x);
            moby->rot.y = normalize_angle(d->velocity.y);
            moby->collision_disable = own_disable;
            d->owner->collision_disable = owner_disable;
            moby->collision = own_collision;
            d->owner->collision = owner_collision;
            d->velocity.z -= g_frame_time_sq * 9.8f;
            moby->rot.x += frame_scale * 0.01f;
            moby->rot.y += frame_scale * 0.02f;
            break;
        }
        case BALL_OPENS: {
            value = probe_ground_height(pos, 0, 0.5f);
            *(int *)&moby->pos.w = 0;
            moby->pos.z = value + 0.2f;
            *(VecQuad *)t = *(VecQuad *)&moby->pos;
            d->child = (Moby *)revive_spawner_pooled_child(d->owner, t, -1);
            moby->state = BALL_SHRINKS;
            break;
        }
        case BALL_SHRINKS: {
            rate = frame_scale * 0.05f;
            moby->scale -= moby->scale * rate;
            child = d->child;
            if (child != 0 && (d->flags & SPAWNER_BALL_GROWS_IT)) {
                child->scale += (child->pclass->scale - child->scale) * rate;
            }
            part = frame_scale * 0.05f;
            scale = moby->scale;
            value = moby->pclass->scale * part;
            if (scale < value) {
                moby->scale = 0.0001f;
                child = d->child;
                if (child == 0 || MOBY_IS_GONE(child) || (d->flags & SPAWNER_BALL_GROWS_IT) == 0 ||
                    child->pclass->scale - 0.01f <= child->scale) {
                    DeleteMoby(moby);
                    return;
                }
            }
        }
    }
    add_ground_shadow((unsigned char *)moby, moby->scale * 0.3f / moby->pclass->scale);
    if (moby->pos.z < 5.0f || 500.0f < moby->pos.z) {
        DeleteMoby(moby);
        return;
    }
    if (moby->pos.x < 5.0f)
        moby->pos.x = 5.0f;
    if (1018.0f < moby->pos.x)
        moby->pos.x = 1018.0f;
    if (moby->pos.y < 5.0f)
        moby->pos.y = 5.0f;
    if (1018.0f < moby->pos.y)
        moby->pos.y = 1018.0f;
    if (moby->pos.z < 5.0f)
        moby->pos.z = 5.0f;
    if (1018.0f < moby->pos.z)
        moby->pos.z = 1018.0f;
}
/* ---- Enemies on the train ---- */

#define ROCKET_ROBOT_HIDDEN \
    14 /* Moby.state: it waits at the start of its path and cannot be seen (train_locomotive.c) */

/* Is this moby a rocket robot that waits hidden? The train asks before it picks the next one. */
int is_rocket_robot_hidden(struct Moby *moby) {
    if (moby->oclass == MOBY_CLASS_ROCKET_ROBOT && moby->state == ROCKET_ROBOT_HIDDEN) {
        return 1;
    }
    return 0;
}
/* Hides a rocket robot and lets it wait at the start of its path. The train calls it when the hero stands on it. */
void hide_rocket_robot(unsigned char *moby) {
    moby[32] = ROCKET_ROBOT_HIDDEN; /* Moby.state */
}
/* ---- Helicopter of the Blargs ---- */

/* Moby.state of the helicopter */
enum HelicopterState {
    HELI_STARTS = 0,
    HELI_ARRIVES = 1, /* along arrive_path, when the hero is in arrive_volume */
    HELI_FIGHTS = 2, /* goes along a route with the hero, turns its guns and fires sparks */
    HELI_MOVES_ON = 3, /* along the exit path to its other route, or up and away */
    HELI_REELS = 4, /* after a hit or a change: slides back for a moment, then goes on with Moby.command */
    HELI_BURSTS = 5
};

/* The point that the guns turn around (moby_point_position). The code uses points 1 to 5 as plain numbers. */
#define HELI_POINT_GUN 0

/* A route that it goes along while it fights */
typedef struct HelicopterRoute {
    PathWalk walk; /* 0x00: point, path and path_number */
    u8 pad20[16];
} HelicopterRoute;

/* Moby.pvars of the helicopter. Numbers of paths, cuboids and mobys are -1 when there is none. */
typedef struct BlargHelicopterVars {
    u8 pad_00[32];
    MobyTargetInfo info; /* 0x20 */
    ColorFade color_fade; /* 0x60 */
    u8 pad_70[176];
    HelicopterRoute route_a; /* 0x120 */
    HelicopterRoute route_b; /* 0x150 */
    Manip gun_yaw_joint; /* 0x180 */
    Manip gun_pitch_joint; /* 0x1C0 */
    f32 yaw_velocity; /* 0x200 */
    s16 shot_timer; /* 0x204: frames until the next spark */
    s16 reel_timer; /* 0x206: frames left of HELI_REELS */
    s32 shoot_volume; /* 0x208: it fires while the target is in here */
    s32 leave_volume; /* 0x20C: it leaves route_a when the target gets here */
    f32 bob; /* 0x210: phase of its movement up and down */
    f32 speed; /* 0x214 */
    f32 roll_velocity; /* 0x218: of Moby.rot.x */
    f32 pitch_velocity; /* 0x21C: of Moby.rot.y */
    f32 gun_yaw; /* 0x220 */
    f32 gun_yaw_velocity; /* 0x224 */
    f32 gun_pitch; /* 0x228 */
    f32 gun_pitch_velocity; /* 0x22C */
    s32 exit_path; /* 0x230: from route_a */
    s32 other_exit_path; /* 0x234: from route_b */
    s32 rider; /* 0x238: number of the enemy that sits in it */
    s32 on_route_b; /* 0x23C */
    Moby *spark; /* 0x240: the last one that it fired */
    s32 other_leave_volume; /* 0x244: as leave_volume, for route_b */
    s32 arrive_volume; /* 0x248 */
    s32 arrive_path; /* 0x24C */
    s32 sound; /* 0x250: voice of the spark, -1 none */
    s32 taunt_timer; /* 0x254: frames that a Taunter makes it look further for Decoys and chickens */
} BlargHelicopterVars;

typedef unsigned int HeliQuad __attribute__((mode(TI)));

/* LevelPath, whose points are Vec4 */
typedef struct HelicopterPath {
    s32 count;
    u8 pad04[12];
    Vec4 points[1]; /* w: how far the next point is */
} HelicopterPath;

/* Its local values, in the order that they have on the stack */
typedef struct HelicopterWork {
    TargetLock target;
    Vec4 movement, projected, offset;
    HitInfo hit;
    Vec4 direction, shot_velocity, shot_origin;
    int segment_a;
    float fraction_a;
    int segment_b;
    float fraction_b;
} HelicopterWork;

#define HELI_CRUISE 10.0f /* per second */
#define HELI_FAST 20.0f /* on the way between two routes */

/* The rider that the helicopter carries with it */
#define RIDER_OF(vars) ((Moby *)(kerwan_mobys + ((vars)->rider << 8)))

/* Leans into the direction it moves in, at most 20 degrees at full speed. */
#define HELI_LEAN(moved)                                                                                              \
    {                                                                                                                 \
        float off, pitch, roll;                                                                                       \
        FastVecAdd(&m->pos, &m->pos, &moved);                                                                         \
        off = FastSubRots(fast_atan2(moved.f[0], moved.f[1]), m->rot.z);                                              \
        pitch = d->speed * DEG(20) * FastCos(off) / (g_frame_time * full_speed);                                      \
        roll = d->speed * -DEG(20) * FastSin(off);                                                                    \
        full_speed *= g_frame_time;                                                                                   \
        roll /= full_speed;                                                                                           \
        m->rot.y = SpringTurn(m->rot.y, pitch, &d->pitch_velocity, g_frame_time_sq * DEG(30), g_frame_time_sq * damp, \
                              g_frame_time * DEG(45));                                                                \
        m->rot.x = SpringTurn(m->rot.x, roll, &d->roll_velocity, g_frame_time_sq * damp, g_frame_time_sq * DEG(120),  \
                              g_frame_time * DEG(90));                                                                \
    }

/* Turns its guns to where w.direction points. */
#define HELI_AIM_GUNS                                                                                  \
    *(HeliQuad *)&w.projected = *(HeliQuad *)&w.direction;                                             \
    matrix_from_basis_rows(&w.offset, &m->rot_row0);                                                   \
    transform_vector(&w.projected, &w.projected, &w.offset);                                           \
    angle = fast_atan2(w.projected.f[0], w.projected.f[1]);                                            \
    d->gun_yaw = SpringTurn(d->gun_yaw, angle, &d->gun_yaw_velocity, g_frame_time_sq * DEG(360),       \
                            g_frame_time_sq * DEG(720), g_frame_time * DEG(360));                      \
    angle = -fast_atan2(vector_length_xy(&w.projected), w.projected.f[2]);                             \
    d->gun_pitch = SpringTurn(d->gun_pitch, angle, &d->gun_pitch_velocity, g_frame_time_sq * DEG(180), \
                              g_frame_time_sq * DEG(360), g_frame_time * DEG(90));                     \
    build_axis_rotation_quaternion(&d->gun_yaw_joint.quat, 2, d->gun_yaw);                             \
    build_axis_rotation_quaternion(&d->gun_pitch_joint.quat, 2, d->gun_pitch);

extern int kerwan_moby_killed[];
extern HelicopterPath *kerwan_paths[];
extern int g_current_level_index MACRO_ADDR;
extern unsigned char help_stats_base[];
extern float g_frame_scale_sq MACRO_ADDR;
extern float blarg_helicopter_bob_period SDATA(blarg_helicopter_bob_period);
extern float blarg_helicopter_bob_amplitude SDATA(blarg_helicopter_bob_amplitude);
extern float blarg_helicopter_path_min_speed_gp SDATA(blarg_helicopter_path_min_speed_gp);

extern void handle_blarg_helicopter_hits(Moby *);

extern char *spawn_homing_spark_projectile(char *, char *, int, int, float);

extern char hero_globals_base[];

#define HELI_PIECE 1591 /* the classes of its three pieces start here */

/* In the pvars of the rider (rocket_robot_update in train_locomotive.c) */
#define RIDER_HEAD 0x150 /* JointTurn */
#define RIDER_PLACE 0x262 /* 1: it does nothing by itself, as in the helicopter; 2: thrown out */

/* Helicopter of the Blargs: one frame. It waits until the hero comes, flies in along a path, and then goes along its
   route at the side of the hero while its guns fire sparks at them. When the hero gets further, it goes to its second
   route, and back. It finds the hero at any distance, a Decoy or a chicken within 40, and within 80 for four seconds
   after a Taunter called it. When it is destroyed, its rider falls out and it breaks into three pieces. */
void blarg_helicopter_update(Moby *m) {
    BlargHelicopterVars *d = (BlargHelicopterVars *)m->pvars;
    HelicopterWork w;
    float target_range = 40.0f;
    float full_speed, damp;
    int index;
    if (d->taunt_timer)
        target_range = 80.0f;
    FindNearestTargetMoby(m, target_range, &w.target);
    /* Destroyed before, or it has no route: it is not there. */
    index = (short)m->save_id;
    if ((kerwan_moby_killed[index >> 5] >> (m->save_id & 31)) & 1) {
        if (d->rider != -1)
            DeleteMoby(RIDER_OF(d));
        DeleteMoby(m);
        return;
    }
    if (d->route_a.walk.path_number == -1 || (m->state != HELI_STARTS && d->info.morph != 1)) {
        if (d->rider != -1)
            DeleteMoby(RIDER_OF(d));
        DeleteMoby(m);
        return;
    }
    /* Called by a Taunter: it looks further, and fires at once when no spark is left. */
    if (d->info.taunter) {
        d->info.taunter = 0;
        d->taunt_timer = scale_ticks(240);
    }
    fast_dec_timer(&d->taunt_timer);
    /* With the cheat for big heads the head of the rider gets 2.5 times as big. */
    if (d->rider != -1) {
        Moby *rider = RIDER_OF(d);
        if (rider->oclass == MOBY_CLASS_ROCKET_ROBOT && (signed char)rider->state >= 0) {
            char *head = (char *)rider->pvars + RIDER_HEAD;
            set_joint_turn_cheat_scale(head, 2.5f);
            update_joint_turn((char *)rider, head, 2, g_frame_scale_sq * 0.03f, g_frame_scale_sq * 0.3f);
        }
    }
    handle_blarg_helicopter_hits((char *)m);
    switch (m->state) {
        /* Once: its values, the rider and the start of its route. When the mission is not done and it has a path to
           come by, that is first. */
        case HELI_STARTS: {
            HelicopterPath **paths;
            m->shadow_range = 32;
            d->info.health = 3.0f;
            d->info.max_health = truncate_float_to_s32(3.0f);
            d->info.morph = 1;
            d->info.weight = 2;
            d->info.look_range = 25;
            d->info.look_priority = 1;
            d->info.look_height = 6;
            d->info.wrench_sound = 0;
            paths = kerwan_paths;
            d->route_a.walk.path = paths[d->route_a.walk.path_number];
            if (d->route_b.walk.path_number != -1)
                d->route_b.walk.path = paths[d->route_b.walk.path_number];
            qcopy(&m->pos, d->route_a.walk.path->points);
            d->route_a.walk.point = 1;
            d->speed = 0;
            d->roll_velocity = 0;
            d->pitch_velocity = 0;
            d->on_route_b = 0;
            AttachManipulator((char *)m, 0, &d->gun_yaw_joint);
            AttachManipulator((char *)m, 1, &d->gun_pitch_joint);
            d->sound = -1;
            d->spark = 0;
            d->gun_yaw = m->rot.z;
            d->gun_yaw_velocity = 0;
            d->gun_pitch = m->rot.y;
            d->gun_pitch_velocity = 0;
            if (m->draw_dist < 128)
                m->draw_dist = 128;
            if (d->rider != -1) {
                Moby *rider = RIDER_OF(d);
                MobyBlendAnimation(rider, 8, 0, 0);
                rider->update_dist = 0;
                rider->collision = 0;
                rider->flags &= ~(MOBY_HIDDEN | MOBY_NO_ANIM);
            }
            if ((VIA_BASE(saved_mission_state))[m->mission + (g_current_level_index << 4)] != MISSION_DONE &&
                d->arrive_path != -1 && d->arrive_volume != -1) {
                HelicopterPath *path = paths[d->arrive_path];
                int i;
                for (i = 0; i < path->count - 2; i++)
                    path->points[i].f[3] = fast_vec_dist(&path->points[i], &path->points[i + 1]);
                *(HeliQuad *)&m->pos = *(HeliQuad *)path->points;
                m->state = HELI_ARRIVES;
                break;
            }
            m->state = HELI_FIGHTS;
            break;
        }
        /* Waits until the hero is in arrive_volume. Then it flies along the path and goes on with its route. */
        case HELI_ARRIVES: {
            HelicopterPath *path = kerwan_paths[d->arrive_path];
            float progress, distance, step, limit, angle;
            if (d->arrive_volume != -1 &&
                !is_point_in_cuboid(&((struct Hero *)VIA_BASE(g_hero))->motion.pos, d->arrive_volume))
                break;
            d->arrive_volume = -1;
            find_nearest_path_point(path, &m->pos, &w.projected, &w.segment_a, &w.fraction_a, 0, 999.0f, 5.0f, 0.0f);
            /* The place 2 further on the path is where it flies to. This takes all pieces for as long as the first. */
            progress = IntToFloat(w.segment_a) * path->points[0].f[3] + w.fraction_a + 2.0f;
            distance = fast_vec_dist(&m->pos, (char *)path + (path->count << 4));
            /* It brakes in time for the end. */
            step = g_frame_time_sq * 10.0f;
            if (distance <= d->speed * d->speed / (step + step)) {
                float speed = d->speed - step;
                limit = blarg_helicopter_path_min_speed_gp * g_frame_time;
                d->speed = speed;
                if (speed < limit)
                    d->speed = limit;
            } else {
                float speed = d->speed + step;
                limit = g_frame_time * HELI_FAST;
                d->speed = speed;
                if (limit < speed)
                    d->speed = limit;
            }
            w.segment_a = truncate_float_to_s32(progress / path->points[0].f[3]);
            w.fraction_a = (progress - IntToFloat(w.segment_a) * path->points[0].f[3]) / path->points[0].f[3];
            if (w.segment_a >= path->count - 1) {
                if (d->route_a.walk.path_number != -1 &&
                    d->speed <= blarg_helicopter_path_min_speed_gp * g_frame_time) {
                    d->on_route_b = 0;
                    qcopy(&m->pos, d->route_a.walk.path->points);
                    d->route_a.walk.point = 1;
                    m->command = HELI_FIGHTS;
                    m->state = HELI_REELS;
                    d->reel_timer = scale_ticks(15);
                    break;
                }
                if (d->speed <= blarg_helicopter_path_min_speed_gp * g_frame_time) {
                    raise_kernel_trap();
                    return;
                }
                w.segment_a = path->count - 2;
                w.fraction_a = 1.0f;
            }
            FastVecSub(&w.projected, &path->points[w.segment_a + 1], &path->points[w.segment_a]);
            FastVecScale(&w.projected, &w.projected, w.fraction_a);
            FastVecAdd(&w.projected, &w.projected, path->points + w.segment_a);
            /* It faces its way at first, and the target on the last eight pieces. */
            if (w.segment_a + 1 < path->count - 8) {
                float *next = (float *)((char *)path + ((w.segment_a + 1) << 4));
                angle = fast_atan2(next[4] - m->pos.x, next[5] - m->pos.y);
                m->rot.z = SpringTurn(m->rot.z, angle, &d->yaw_velocity, 0.01f, 0.3f, 0.1f);
            } else {
                angle = fast_atan2(w.target.pos.f[0] - m->pos.x, w.target.pos.f[1] - m->pos.y);
                m->rot.z = SpringTurn(m->rot.z, angle, &d->yaw_velocity, 0.01f, 0.3f, 0.1f);
            }
            FastVecSub(&w.movement, &w.projected, &m->pos);
            distance = FastVecLength(&w.movement);
            if (d->speed < distance)
                distance = d->speed;
            vec_scale_to_length(&w.movement, &w.movement, distance);
            full_speed = HELI_FAST;
            damp = DEG(60);
            HELI_LEAN(w.movement)
            break;
        }
        /* Turns to its target and goes along its route with it. When the target is in the leave volume it moves on;
           in shoot_volume it gets a spark every 6 seconds. */
        case HELI_FIGHTS: {
            HelicopterRoute *route = d->on_route_b ? &d->route_b : &d->route_a;
            int point = route->walk.point;
            float angle = fast_atan2(w.target.pos.f[0] - m->pos.x, w.target.pos.f[1] - m->pos.y);
            Moby *projectile;
            float distance, other_distance;
            m->rot.z = SpringTurn(m->rot.z, angle, &d->yaw_velocity, 0.01f, 0.3f, 0.1f);
            projectile = d->spark;
            /* Its guns turn to the spark while one flies, else to the target. */
            if (!projectile || projectile->oclass != MOBY_CLASS_HELICOPTER_SPARK || MOBY_IS_GONE(projectile)) {
                moby_point_position(m, HELI_POINT_GUN, &w.movement);
                FastVecSub(&w.direction, &w.target.pos, &w.movement);
                HELI_AIM_GUNS
                d->spark = 0;
            } else {
                moby_point_position(m, HELI_POINT_GUN, &w.movement);
                FastVecSub(&w.direction, &d->spark->pos, &w.movement);
                HELI_AIM_GUNS
            }
            /* On to the next point when the target is nearer to that one. */
            if (point > 0 && point < route->walk.path->count - 1) {
                float node_distance = vec_distance_xy(&route->walk.path->points[point], &w.target.pos);
                if (node_distance < 20.0f && absolute_float(w.target.pos.f[2] - m->pos.z) < 10.0f &&
                    node_distance < fast_vec_dist(&route->walk.path->points[point + 1], &w.target.pos) &&
                    point < route->walk.path->count - 2)
                    route->walk.point++;
            }
            /* It brakes near the point, and when the point is nearer to the target than it is. In that case it also
               flies backwards: the speed goes the other way. */
            FastVecSub(&w.direction, &route->walk.path->points[point], &m->pos);
            distance = FastVecLength(&w.direction);
            if (distance < d->speed * d->speed / ((g_frame_time_sq * 4.0f) * 2.0f) ||
                fast_vec_dist(&route->walk.path->points[point], &w.target.pos) <
                    fast_vec_dist(&m->pos, &w.target.pos)) {
                d->speed -= g_frame_time_sq * 4.0f;
                if (d->speed < 0)
                    d->speed = 0;
            } else {
                d->speed += g_frame_time_sq * 4.0f;
                if (g_frame_time * HELI_CRUISE < d->speed)
                    d->speed = g_frame_time * HELI_CRUISE;
            }
            distance = fast_vec_dist(&route->walk.path->points[point], &w.target.pos);
            other_distance = fast_vec_dist(&m->pos, &w.target.pos);
            if (distance < other_distance)
                vec_scale_to_length(&w.direction, &w.direction, -d->speed);
            else
                vec_scale_to_length(&w.direction, &w.direction, d->speed);
            full_speed = HELI_CRUISE;
            damp = DEG(60);
            HELI_LEAN(w.direction)
            if (is_point_in_cuboid(&w.target.pos, d->on_route_b ? d->other_leave_volume : d->leave_volume)) {
                if (d->on_route_b ? d->other_exit_path != -1 : d->exit_path != -1) {
                    HelicopterPath *path = kerwan_paths[d->on_route_b ? d->other_exit_path : d->exit_path];
                    int i;
                    for (i = 0; i < path->count - 2; i++)
                        path->points[i].f[3] = fast_vec_dist(&path->points[i], &path->points[i + 1]);
                }
                m->command = HELI_MOVES_ON;
                m->state = HELI_REELS;
                d->reel_timer = scale_ticks(15);
                break;
            } else if (is_point_in_cuboid(&w.target.pos, d->shoot_volume) &&
                       (FastDecTimer(&d->shot_timer) || (!d->spark && d->taunt_timer))) {
                d->shot_timer = scale_ticks(360);
                qcopy(&w.shot_origin, &w.target.pos);
                FastVecSub(&w.shot_velocity, &w.shot_origin, &w.movement);
                vec_set_length_xy(&w.shot_velocity, &w.shot_velocity, g_frame_time * 6.0f);
                w.shot_velocity.f[2] = 0;
                d->spark = (Moby *)spawn_homing_spark_projectile((char *)&w.shot_velocity, (char *)&w.movement, (int)m,
                                                                 scale_ticks(240), w.target.pos.f[2]);
            }
            break;
        }
        /* Along the exit path to the start of its other route. */
        case HELI_MOVES_ON: {
            HelicopterPath *path;
            float progress, distance, step, limit, angle;
            if (d->exit_path == -1) {
                /* No path: up, to a height of 200. */
                ApproachValue(&m->pos.z, 200.0f, g_frame_time * 8.0f);
                m->rot.y = SpringTurn(m->rot.y, 0.0f, &d->pitch_velocity, g_frame_time_sq * DEG(30),
                                      g_frame_time_sq * DEG(60), g_frame_time * DEG(45));
                m->rot.x = SpringTurn(m->rot.x, 0.0f, &d->roll_velocity, g_frame_time_sq * DEG(30),
                                      g_frame_time_sq * DEG(60), g_frame_time * DEG(45));
                break;
            }
            /* BUG: only exit_path was tested above. On route B without an other_exit_path (HELI_FIGHTS tests it for -1)
               this reads entry -1. */
            path = kerwan_paths[d->on_route_b ? d->other_exit_path : d->exit_path];
            find_nearest_path_point(path, &m->pos, &w.projected, &w.segment_b, &w.fraction_b, 0, 999.0f, 5.0f, 0.0f);
            progress = IntToFloat(w.segment_b) * path->points[0].f[3] + w.fraction_b + 2.0f;
            distance = fast_vec_dist(&m->pos, (char *)path + (path->count << 4));
            /* It brakes in time for the end. */
            step = g_frame_time_sq * 10.0f;
            if (distance <= d->speed * d->speed / (step + step)) {
                float speed = d->speed - step;
                limit = blarg_helicopter_path_min_speed_gp * g_frame_time;
                d->speed = speed;
                if (speed < limit)
                    d->speed = limit;
            } else {
                float speed = d->speed + step;
                limit = g_frame_time * HELI_FAST;
                d->speed = speed;
                if (limit < speed)
                    d->speed = limit;
            }
            w.segment_b = truncate_float_to_s32(progress / path->points[0].f[3]);
            w.fraction_b = (progress - IntToFloat(w.segment_b) * path->points[0].f[3]) / path->points[0].f[3];
            if (w.segment_b >= path->count - 1) {
                if (d->other_exit_path != -1 && d->route_b.walk.path_number != -1 &&
                    d->speed <= blarg_helicopter_path_min_speed_gp * g_frame_time) {
                    HelicopterRoute *route;
                    d->on_route_b ^= 1;
                    route = d->on_route_b ? &d->route_b : &d->route_a;
                    qcopy(&m->pos, route->walk.path->points);
                    route->walk.point = 1;
                    m->command = HELI_FIGHTS;
                    m->state = HELI_REELS;
                    d->reel_timer = scale_ticks(15);
                    break;
                }
                if (d->speed <= blarg_helicopter_path_min_speed_gp * g_frame_time) {
                    raise_kernel_trap();
                    return;
                }
                w.segment_b = path->count - 2;
                w.fraction_b = 1.0f;
            }
            FastVecSub(&w.projected, &path->points[w.segment_b + 1], &path->points[w.segment_b]);
            FastVecScale(&w.projected, &w.projected, w.fraction_b);
            FastVecAdd(&w.projected, &w.projected, path->points + w.segment_b);
            angle = fast_atan2(w.target.pos.f[0] - m->pos.x, w.target.pos.f[1] - m->pos.y);
            m->rot.z = SpringTurn(m->rot.z, angle, &d->yaw_velocity, 0.01f, 0.3f, 0.1f);
            FastVecSub(&w.movement, &w.projected, &m->pos);
            distance = FastVecLength(&w.movement);
            if (d->speed < distance)
                distance = d->speed;
            vec_scale_to_length(&w.movement, &w.movement, distance);
            full_speed = HELI_FAST;
            damp = DEG(60);
            HELI_LEAN(w.movement)
            break;
        }
        /* Slides back until the time is over. */
        case HELI_REELS:
            if (FastDecTimer(&d->reel_timer))
                m->state = m->command;
            else {
                d->speed -= g_frame_time_sq * 4.0f;
                if (d->speed < 0)
                    d->speed = 0;
                full_speed = HELI_CRUISE;
                damp = DEG(60);
                w.movement.f[0] = FastCos(m->rot.z) * -d->speed;
                w.movement.f[1] = FastSin(m->rot.z) * -d->speed;
                w.movement.f[2] = 0;
                HELI_LEAN(w.movement)
            }
            break;
        /* Throws out the rider, explodes and leaves its three pieces. */
        case HELI_BURSTS: {
            float angle;
            int i;
            *(HeliQuad *)&w.movement = 0;
            angle = random_angle_radians();
            moby_point_position(m, 4, &w.projected);
            /* Four places round its point 4; nothing uses them. */
            for (i = 0; i < 4; i++) {
                w.offset.f[0] = FastCos(angle) * 1.5f;
                w.offset.f[1] = FastSin(angle) * 1.5f;
                w.offset.f[2] = 0;
                angle = FastAddRots(angle, DEG(90));
                add_vectors(&w.hit.push, &w.offset, &w.projected);
            }
            moby_point_position(m, 5, &w.offset);
            /* The rider is thrown out, by a hit that kills it. */
            if (d->rider != -1) {
                Moby *rider = RIDER_OF(d);
                rider->pvars[RIDER_PLACE] = 2;
                rider->update_dist = 255;
                rider->flags &= ~(MOBY_NO_UPDATE | MOBY_NO_BOUNDS);
                w.hit.damage = 20.0f;
                w.hit.flags = HIT_FROM_HERO;
                w.hit.has_push = 1;
                w.hit.source = m;
                FastVecSub(&w.hit.push, &rider->pos, &m->pos);
                vec_set_length_xy(&w.hit.push, &w.hit.push, 1.0f);
                w.hit.push.f[2] = 1.0f;
                w.hit.push.f[3] = HIT_PUSH_MARK;
                w.hit.kind = HIT_KIND_BLAST;
                w.hit.strength = 3;
                w.hit.source_class = m->oclass;
                record_moby_hit(rider, &w.hit);
            }
            spawn_explosion(m, &w.movement, &m->pos, 0.0f, 0.0f, 20, 3, 4, 4.0f, 2.0f, 100000.0f, 3.0f, 2, 15.0f, 1, 1,
                            -1, 0);
            SetDeathBits(m, 0, -1);
            SpawnBreakFragment(m, HELI_PIECE, &m->pos, &m->rot, 0, 0, 0.0f, kerwan_zero_vec, kerwan_zero_vec,
                               kerwan_zero_vec);
            SpawnBreakFragment(m, HELI_PIECE + 1, &m->pos, &m->rot, 0, 0, 0.0f, kerwan_zero_vec, kerwan_zero_vec,
                               kerwan_zero_vec);
            SpawnBreakFragment(m, HELI_PIECE + 2, &m->pos, &m->rot, 0, 0, 0.0f, kerwan_zero_vec, kerwan_zero_vec,
                               kerwan_zero_vec);
            DetachManipulator(m, &d->gun_yaw_joint);
            DetachManipulator(m, &d->gun_pitch_joint);
            if (d->sound != -1) {
                unsigned char *audio = (unsigned char *)(VIA_BASE(voice_pool) + d->sound * VOICE_SIZE);
                if (*(Moby **)(audio + VOICE_POOL_OWNER) == m && audio[VOICE_POOL_STATE])
                    Sound_StopSlot(d->sound);
            }
            d->sound = -1;
            DeleteMoby(m);
            return;
        }
        default:
            break;
    }
    if (m->visible && fast_vec_dist(&m->pos, kerwan_camera_pos) < 40.0f)
        set_ground_height_band(m);
    /* It bobs up and down: last frame's part goes, this frame's comes. */
    m->pos.z -= blarg_helicopter_bob_amplitude * FastCos(d->bob);
    d->bob = FastAddRots(d->bob, DEG(360) / scale_frames(blarg_helicopter_bob_period * 60.0f));
    m->pos.z += blarg_helicopter_bob_amplitude * FastCos(d->bob);
    if (d->rider != -1) {
        Moby *rider = RIDER_OF(d);
        *(HeliQuad *)&rider->pos = *(HeliQuad *)&m->pos;
        *(HeliQuad *)&rider->rot = *(HeliQuad *)&m->rot;
        MobyAnimAdvance(rider);
        moby_build_matrix(rider);
        rider->flags |= MOBY_NO_UPDATE | MOBY_NO_BOUNDS;
    }
}

/* What a hit does to the helicopter: takes health away and lets it flash. A push makes it lean away from where the hit
   came from (up to 20 degrees to the side) and reel for a second. */
void handle_blarg_helicopter_hits(Moby *m) {
    int result;
    float damage;
    int response;
    BlargHelicopterVars *d;
    struct HitMessage *hit;
    float from, off, pitch, roll;
    d = (BlargHelicopterVars *)m->pvars;
    damage = 0.0f;
    hit = (struct HitMessage *)MobyGetHitMessage(m, HIT_HURTS_ENEMIES, 0);
    response = ComputeHitResponse(m, hit, &d->info, 0, &result, &damage, 0, HIT_WEIGHT_OF_TARGET);
    if (result != HIT_RESULT_NONE && m->state != HELI_BURSTS) {
        float left = d->info.health - damage;
        d->info.health = left;
        if (response == HIT_KILLS || left <= 0.0f) {
            m->state = HELI_BURSTS;
        } else if (response != HIT_IGNORED) {
            d->color_fade.color[0] = 180;
            StartColorFade(m, &d->color_fade);
            if (hit->push.f[3] == HIT_PUSH_MARK && m->state != HELI_REELS) {
                from = fast_atan2(m->pos.x - hit->place.f[0], m->pos.y - hit->place.f[1]);
                off = FastSubRots(from, m->rot.z);
                pitch = FastCos(off) * DEG(5);
                roll = FastSin(off) * -DEG(20);
                if (absolute_float(m->rot.x) < absolute_float(roll)) {
                    m->rot.x = roll;
                    d->roll_velocity = 0.0f;
                }
                if (absolute_float(m->rot.y) < absolute_float(pitch)) {
                    m->rot.y = pitch;
                    d->pitch_velocity = 0.0f;
                }
                d->speed = g_frame_time * 4.0f;
                d->reel_timer = scale_ticks(60);
                m->command = m->state;
                m->state = HELI_REELS;
                Moby_PlaySound(1, 0, m);
            }
        }
    }
    m->hit_slot = MOBY_NO_HIT;
    StepColorFade(m, &d->color_fade);
}

/* ---- Statue ---- */

/* Moby.state of the statue */
enum StatueState { STATUE_STARTS = 0, STATUE_STANDS = 1, STATUE_BREAKS = 2 };

#define STATUE_PIECE 1831 /* the classes of its three pieces start here */

/* A statue: breaks into three pieces and drops bolts when anything hits it. */
void statue_update(Moby *m) {
    int broken = 0;
    float zero;
    char *still, *pos, *rot;
    struct HitMessage *hit = (struct HitMessage *)MobyGetHitMessage(m, HIT_FROM_MOBY, 0);
    switch (m->state) {
        case STATUE_STARTS:
            m->state = STATUE_STANDS;
            break;
        case STATUE_STANDS:
            if (hit != 0) {
                if (hit->damage > 0.0f)
                    broken = 1;
            }
            if (broken)
                m->state = STATUE_BREAKS;
            break;
        case STATUE_BREAKS:
            Moby_PlaySound(0, 0, m);
            zero = 0.0f;
            still = kerwan_zero_vec;
            pos = (unsigned char *)&m->pos;
            spawn_proximity_gated_bolts(m);
            rot = (unsigned char *)&m->rot;
            SpawnBreakFragment(m, STATUE_PIECE, pos, rot, 0, 0, zero, still, still, still);
            SpawnBreakFragment(m, STATUE_PIECE + 1, pos, rot, 0, 0, zero, still, still, still);
            SpawnBreakFragment(m, STATUE_PIECE + 2, pos, rot, 0, 0, zero, still, still, still);
            DeleteMoby(m);
            break;
    }
}
/* ---- Spark of the helicopters ---- */

typedef int u128_2D5B88 __attribute__((mode(TI)));

/* Moby.pvars of the spark */
typedef struct HelicopterSparkVars {
    Vec4A velocity; /* 0x00 per frame; w is the height that it goes to */
    Moby *helicopter; /* 0x10 */
    int timer; /* 0x14 frames left */
    int side; /* 0x18 which of the two guns the last arc came from */
} HelicopterSparkVars;

/* Moby.state of the spark */
enum HelicopterSparkState { SPARK_FLIES = 1, SPARK_ENDS = 2 };

/* The voice of the spark, in the pvars of the two helicopters that fire it */
#define BLARG_HELICOPTER_SOUND 592 /* BlargHelicopterVars.sound */
#define HELICOPTER_233_SOUND 440
/* Two states of the helicopter of Quartu: HELI_HIDDEN and HELI_DEAD in gates_helicopters_ultramechs.c */
#define HELICOPTER_233_HIDDEN 1
#define HELICOPTER_233_DEAD 64

#define SPARK_HIT_SOMEBODY        \
    (kerwan_coll_hit_moby != 0 && \
     (kerwan_coll_hit_moby == g_hero.moby || kerwan_coll_hit_moby->oclass == MOBY_CLASS_DRONE))

extern char kerwan_coll_hit_point[];
extern char kerwan_coll_hit_normal[];
extern Moby *kerwan_coll_hit_moby;
extern float homing_spark_turn_rate_degrees_gp SDATA(homing_spark_turn_rate_degrees_gp);

/* Spark: one frame. It flies over the ground after the hero (or a Decoy or a chicken within 20) at the speed that it
   was fired with, and turns toward them slowly, as long as they are in front of it. Every 6 ticks one of the two guns
   of the helicopter, in turn, sends an arc to it; where the arc meets something, sparks fly. What the arc touches takes
   2 damage, and the spark ends when that was the hero or a drone. It also ends with its time or its helicopter. */
void helicopter_spark_update(Moby *moby) {
    TargetLock target;
    Vec4A unused_pos;
    HitInfo hit;
    Vec4A push;
    Vec4A gun;
    Vec4A way;
    Vec4A end;
    Vec4A aside;
    Vec4A goal;
    Vec4A particle_way;
    Vec4A work;
    Vec4A beam;
    Vec4A beam_start;
    float yaw;
    int *sound = 0;
    HelicopterSparkVars *d = (HelicopterSparkVars *)moby->pvars;
    int state;
    int i;
    int j;
    float max_rise;
    float distance;

    FindNearestTargetMoby(moby, 20.0f, &target);
    if (d->helicopter->oclass == MOBY_CLASS_BLARG_HELICOPTER_631) {
        sound = (int *)(d->helicopter->pvars + BLARG_HELICOPTER_SOUND);
    } else if (d->helicopter->oclass == MOBY_CLASS_HELICOPTER_233) {
        sound = (int *)(d->helicopter->pvars + HELICOPTER_233_SOUND);
        if (d->helicopter->state == HELICOPTER_233_DEAD || d->helicopter->state == HELICOPTER_233_HIDDEN) {
            moby->state = SPARK_ENDS;
        }
    }
    state = moby->state;
    switch (state) {
        case SPARK_FLIES:
            vec_set_length_xy(&push, d, 1.0f);
            d->velocity.z = 1.0f;
            make_hit_descriptor(&hit, moby, HIT_FROM_MOBY | HIT_HURTS_HERO | 2, 2.0f, &push);
            vec_set_length_xy(&hit, &hit, 1.0f);
            hit.push.f[2] = 1.0f;
            hit.push.f[3] = HIT_PUSH_MARK;
            /* The state, 1, is also the kind (HIT_KIND_SHOT) and the strength. */
            hit.kind = state;
            hit.strength = state;
            hit.source_class = moby->oclass;
            qcopy(&unused_pos, &moby->pos);
            /* It gets a tenth nearer to its height each frame, 8 per second at most. */
            d->velocity.z = -(moby->pos.z - d->velocity.w) / 10.0f;
            max_rise = g_frame_time * 8.0f;
            if (d->velocity.z > max_rise) {
                d->velocity.z = max_rise;
            } else if (d->velocity.z < -max_rise) {
                d->velocity.z = -max_rise;
            }
            yaw = fast_atan2(d->velocity.x, d->velocity.y);
            if (FastDiffRots(yaw, fast_atan2(target.pos.f[0] - moby->pos.x, target.pos.f[1] - moby->pos.y)) < DEG(90)) {
                step_angle_toward_target(&yaw, 0,
                                         fast_atan2(target.pos.f[0] - moby->pos.x, target.pos.f[1] - moby->pos.y),
                                         homing_spark_turn_rate_degrees_gp * DEG_TO_RAD * g_frame_time);
                d->velocity.x = FastCos(yaw) * vector_length_xy(d);
                d->velocity.y = FastSin(yaw) * vector_length_xy(d);
            }
            FastVecAdd(&moby->pos, &moby->pos, d);
            distance = vec_distance_xy(&moby->pos, &d->helicopter->pos);
            /* It sounds, and gets arcs, only while it is further from the helicopter than that is above the target. */
            if (sound != 0) {
                int voice = *sound;
                if (d->helicopter->pos.z - target.pos.f[2] < distance) {
                    if (voice_is_playing(d->helicopter, voice) == 0) {
                        *sound = Moby_PlaySound(0, 4, d->helicopter);
                    }
                } else {
                    if (voice != -1) {
                        char *voice_row = voice_pool + voice * VOICE_SIZE;
                        if (*(Moby **)(voice_row + VOICE_POOL_OWNER) == d->helicopter &&
                            *(unsigned char *)(voice_row + VOICE_POOL_STATE) != 0) {
                            Sound_StopSlot(voice);
                        }
                    }
                    *sound = -1;
                }
            }
            if (d->helicopter->pos.z - target.pos.f[2] < distance) {
                if (d->timer % scale_ticks(6) == 0) {
                    d->side ^= 1;
                    aside.x = FastCos(FastAddRots(yaw, d->side ? DEG(90) : -DEG(90))) * 0.25f;
                    aside.y = FastSin(FastAddRots(yaw, d->side ? DEG(90) : -DEG(90))) * 0.25f;
                    aside.z = 0.0f;
                    FastVecAdd(&goal, &moby->pos, &aside);
                    moby_point_position(d->helicopter, 3 - d->side, &gun);
                    FastVecSub(&way, &goal, &gun);
                    FastVecScale(&end, &way, 2.0f);
                    FastVecAdd(&end, &end, &gun);
                    /* Particles at the gun. */
                    for (i = 0; i < 5; i++) {
                        *(u128_2D5B88 *)&work = 0;
                        work.x = random_float_between(-1.0f, 1.0f);
                        work.y = random_float_between(-1.0f, 1.0f);
                        work.z = random_float_between(-1.0f, 1.0f);
                        particle_way = work;
                        vec_scale_to_length(&particle_way, &particle_way, FastVecLength(&way) * 0.65f);
                        FastVecAdd(&particle_way, &way, &particle_way);
                        vec_scale_to_length(&particle_way, &particle_way,
                                            random_float_between(g_frame_time * 5.0f, g_frame_time * 15.0f));
                        spawn_fading_particle(&gun, &particle_way, 0x5F2F4F6F,
                                              random_int_between(scale_ticks(5), scale_ticks(10)), 50000.0f);
                    }
                    vec_scale_to_length(&way, &way, g_frame_time * 0.5f);
                    spawn_fading_particle(&gun, &way, 0x2F4F7F7F, random_int_between(scale_ticks(4), scale_ticks(7)),
                                          400000.0f);
                    /* The arc: a beam from the gun to where the spark is in 6 ticks, 2 long, 100 per second fast. */
                    FastVecScale(&work, d, scale_frames(6.0f));
                    FastVecAdd(&work, &work, &moby->pos);
                    FastVecSub(&work, &work, &aside);
                    FastVecSub(&beam, &work, &gun);
                    vec_scale_to_length(&work, &beam, 2.0f);
                    FastVecSub(&beam_start, &gun, &work);
                    particle_way = beam_start;
                    FastVecAdd(&work, &work, &particle_way);
                    vec_scale_to_length(&beam, &beam, g_frame_time * 100.0f);
                    spawn_beam_shot_particle(d->helicopter, &particle_way, &work, &beam, scale_ticks(45));
                    /* The line from the gun through the spark, twice as long: where does it meet something? */
                    if (coll_line(&gun, &end, 0, d->helicopter, 0) != 0) {
                        qcopy(&gun, kerwan_coll_hit_point);
                        vec_scale_to_length(&way, &way, g_frame_time * 10.0f);
                        for (j = 0; j < 10; j++) {
                            *(u128_2D5B88 *)&work = 0;
                            work.x = random_float_between(-1.0f, 1.0f);
                            work.y = random_float_between(-1.0f, 1.0f);
                            work.z = random_float_between(-1.0f, 1.0f);
                            particle_way = work;
                            reflect_vector(&work, &way, kerwan_coll_hit_normal);
                            vec_scale_to_length(&particle_way, &particle_way, FastVecLength(&work) * 0.5f);
                            FastVecAdd(&work, &work, &particle_way);
                            vec_scale_to_length(&work, &work,
                                                random_float_between(g_frame_time * 3.0f, g_frame_time * 6.0f));
                            spawn_fading_particle(&gun, &work, 0x7F2F4F6F,
                                                  random_int_between(scale_ticks(15), scale_ticks(20)), 30000.0f);
                        }
                        /* Whoever is up to 1 before that place, 2 above it or within 0.5 of the spark is hit. */
                        vec_scale_to_length(&way, &way, -1.0f);
                        FastVecAdd(&end, &gun, &way);
                        if (coll_line(&gun, &end, COLL_BOTH_SIDES, d->helicopter, &hit) != 0 && SPARK_HIT_SOMEBODY) {
                            moby->state = SPARK_ENDS;
                        }
                        qcopy(&end, &gun);
                        end.z += 2.0f;
                        if (coll_line(&gun, &end, COLL_BOTH_SIDES, d->helicopter, &hit) != 0 && SPARK_HIT_SOMEBODY) {
                            moby->state = SPARK_ENDS;
                        }
                        if (coll_sphere_mobys(&moby->pos, 0.5f, COLL_BOTH_SIDES, moby, &hit) != 0 &&
                            SPARK_HIT_SOMEBODY) {
                            moby->state = SPARK_ENDS;
                        }
                    }
                }
            }
            if (fast_dec_timer(&d->timer) != 0 || d->helicopter == 0 || d->helicopter->state == MOBY_FREE ||
                d->helicopter->state == MOBY_DELETED) {
                moby->state = SPARK_ENDS;
            }
            break;
        case SPARK_ENDS:
            if (sound != 0) {
                int voice = *sound;
                if (voice != -1) {
                    char *voice_row = voice_pool + voice * VOICE_SIZE;
                    if (*(Moby **)(voice_row + VOICE_POOL_OWNER) == d->helicopter &&
                        *(unsigned char *)(voice_row + VOICE_POOL_STATE) != 0) {
                        Sound_StopSlot(voice);
                    }
                }
                *sound = -1;
            }
            DeleteMoby(moby);
            break;
    }
}

/* Fires a spark at a place with a velocity (per frame), for some frames. `height` is where it flies then. */
char *spawn_homing_spark_projectile(char *velocity, char *pos, int helicopter, int frames, float height) {
    Moby *m = (char *)CreateMoby(MOBY_CLASS_HELICOPTER_SPARK);
    struct HomingSparkVars *vars;
    if (m != 0) {
        m->update_dist = 255;
        m->draw_dist = 126;
        m->visible = 1;
        m->state = SPARK_FLIES;
        vars = (struct HomingSparkVars *)m->pvars;
        qcopy(&m->pos, pos);
        qcopy(&vars->velocity, velocity);
        vars->height = height;
        vars->timer = frames;
        vars->helicopter = helicopter;
        vars->side = 0;
    }
    return m;
}
/* ---- People ---- */

extern int kerwan_game_mode MACRO_ADDR;
extern unsigned char gCheats[] MACRO_ADDR;
extern CutsceneState kerwan_cutscene_state;
extern unsigned char kerwan_big_head_manipulator[];
extern float shared_manipulator_attachment_scale SDATA(shared_manipulator_attachment_scale);

/* The cheat for big heads, in a cutscene: makes the head (joint 1) of the actor that stands in for a character bigger.
   The actor is found by the class of the character. There is one manipulator, so one head at a time. */
void attach_shared_manipulator_to_matching_class_moby(Moby *npc) {
    if (kerwan_game_mode == GAME_MODE_CUTSCENE && gCheats[CHEAT_BIG_HEAD_NPCS] != 0) {
        int i;
        for (i = 0; i < kerwan_cutscene_state.moby_count; i++) {
            Moby *actor = kerwan_cutscene_state.mobys[i];
            if (actor->oclass == npc->oclass) {
                Manip *head = (Manip *)kerwan_big_head_manipulator;
                if (head->attached == 0) {
                    AttachManipulator(actor, 1, head);
                    head->scale.f[0] = shared_manipulator_attachment_scale;
                    head->scale.f[1] = shared_manipulator_attachment_scale;
                    head->scale.f[2] = shared_manipulator_attachment_scale;
                }
            }
        }
    }
}
typedef u32 u128 __attribute__((mode(TI), aligned(16)));

/* Fred (FRED_1) only appears in scenes: in play he goes in his first frame. The distance and the angle to the hero are
   worked out for nothing.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/gameplay/entities/00291918.c, FUN_L03_002dc310. */
void fred_1_update(Moby *m) {
    float v[12]; /* unused; sets the frame size */
    fast_vec_dist(&m->pos, g_hero.motion.pos.f);
    FastDiffRots(fast_atan2(g_hero.motion.pos.f[0] - m->pos.x, g_hero.motion.pos.f[1] - m->pos.y), m->rot.z);
    DeleteMoby(m);
}
extern void attach_cutscene_fixed_scale_manipulator(char *);

extern char kerwan_qwark_no_hero_cuboid_msg[];
extern char kerwan_qwark_no_cutscene_moby_msg[];
extern char kerwan_qwark_no_segment_switch_msg[];

/* Moby.state of Qwark on Rilgar */
enum QwarkRilgarState { QWARK_STARTS = 0, QWARK_WAITS = 1, QWARK_TALKS = 2, QWARK_DONE = 3 };

/* Moby.pvars of Qwark on Rilgar. Numbers are -1 when there is none. */
typedef struct {
    JointTurn head; /* 0x00 joint 0: the cheat for big heads makes this one bigger */
    JointTurn body; /* 0x80 joint 1 */
    Vec4 look_at; /* 0x100: a place that it looks at when the hero does not move near it */
    u8 pad110[8];
    s32 watch_timer; /* 0x118: frames that it still looks at the hero */
    s32 look_timer; /* 0x11C: frames until it chooses another place */
    s32 talk_volume; /* 0x120: cuboid; it talks when the hero gets here */
    s32 other_moby; /* 0x124: not in state 0: Qwark is not here any more */
    s32 told_moby; /* 0x128: gets state 3 then */
} QwarkRilgarVars;

/* Captain Qwark on Rilgar (QWARK_RILGAR; also QWARK_UMBRIS): one frame. Talks when the hero comes into his
   place. While he stands he looks at a hero who moves within 8 in front of him, and for two seconds more; else at
   places around him, a new one every 3 to 5 seconds. The head does 0.6 of the turn and the body 0.4. */
void qwark_rilgar_update(Moby *m) {
    Moby *moby = m;
    QwarkRilgarVars *vars;
    float rate;
    float damping;
    int tracking;
    float target[4];
    float eye[4];
    float way[4];

    vars = (QwarkRilgarVars *)moby->pvars;
    attach_cutscene_fixed_scale_manipulator(m);
    if (moby->visible != 0) {
        if (fast_vec_dist(&moby->pos, kerwan_camera_pos) < 30.0f) {
            set_ground_height_band(m);
            moby->shadow_range = 24;
        }
    }
    switch (moby->state) {
        case QWARK_STARTS:
            moby->update_dist = 255;
            if (vars->talk_volume == -1)
                STUB_printf(kerwan_qwark_no_hero_cuboid_msg);
            if (vars->told_moby == -1)
                STUB_printf(kerwan_qwark_no_cutscene_moby_msg);
            if (vars->other_moby == -1) {
                STUB_printf(kerwan_qwark_no_segment_switch_msg);
            } else if (((Moby *)kerwan_mobys)[vars->other_moby].state != 0) {
                if (vars->told_moby != -1)
                    ((Moby *)kerwan_mobys)[vars->told_moby].state = 3;
                DeleteMoby(m);
                return;
            }
            moby->state = QWARK_WAITS;
            break;
        case QWARK_WAITS:
            if (vars->talk_volume != -1 && is_point_in_cuboid(&g_hero.motion.pos, vars->talk_volume)) {
                set_moby_map_point_state(m, 1);
                moby->state = QWARK_TALKS;
            }
            break;
        case QWARK_TALKS:
            moby->state = QWARK_DONE;
            break;
    }
    rate = 0.02f;
    damping = 0.3f;
    tracking = 0;
    if (moby->next_seq == 0) { /* he stands */
        tracking = 1;
        if (vec_distance_xy(&moby->pos, &g_hero.motion.pos) < 8.0f &&
            FastDiffRots(moby->rot.z, fast_atan2(g_hero.motion.body_center.f[0] - moby->pos.x,
                                                 g_hero.motion.body_center.f[1] - moby->pos.y)) < DEG(90)) {
            /* A hero who moves is watched on for 120 ticks. */
            if (FastVecLength(&g_hero.motion.displacement) > 0.01f)
                vars->watch_timer = scale_ticks(120);
            else
                fast_dec_timer(&vars->watch_timer);
        } else if (vars->watch_timer != 0) {
            vars->watch_timer = 0;
            qcopy(&vars->look_at, &g_hero.motion.body_center);
        }
        if (fast_dec_timer(&vars->look_timer)) {
            float heading;
            vars->look_timer = truncate_float_to_s32(scale_frames(random_float_between(180.0f, 300.0f)));
            heading = FastAddRots(moby->rot.z, random_float_between(-90.0f, 90.0f) * DEG_TO_RAD);
            BuildSphericalOffset(&vars->look_at, 6.0f, heading, random_float_between(0.0f, 30.0f) * DEG_TO_RAD);
            FastVecAdd(&vars->look_at, &vars->look_at, &moby->pos);
        }
        if (vars->watch_timer != 0) {
            qcopy(target, &g_hero.motion.body_center);
            rate = 0.04f;
            damping = 0.3f;
        } else {
            qcopy(target, &vars->look_at);
        }
    }
    if (tracking) {
        float yaw;
        float pitch;
        qcopy(eye, &moby->pos);
        eye[2] += 1.0f;
        FastVecSub(way, target, eye);
        yaw = FastSubRots(fast_atan2(way[0], way[1]), moby->rot.z);
        pitch = -fast_atan2(vector_length_xy(way), way[2]);
        if (yaw > DEG(90))
            yaw = DEG(90);
        else if (yaw < -DEG(90))
            yaw = -DEG(90);
        if (pitch > DEG(30))
            pitch = DEG(30);
        else if (pitch < -DEG(30))
            pitch = -DEG(30);
        vars->head.pitch = pitch;
        vars->head.yaw = yaw * 0.6f;
        vars->body.yaw = yaw * 0.4f;
    }
    if (gCheats[CHEAT_BIG_HEAD_NPCS] != 0)
        vars->head.scale = 2.75f;
    update_joint_turn(m, (char *)&vars->head, 0, rate * g_frame_scale_sq, damping * g_frame_scale_sq);
    update_joint_turn(m, (char *)&vars->body, 1, rate * g_frame_scale_sq, damping * g_frame_scale_sq);
}

/* The other versions have it at an address of their own that the tools cannot find. */
#if defined(VERSION_US)
extern char kerwan_textured_grid[] __asm__("D_U_L03_001DC1A0");
#elif defined(VERSION_PAL_V1)
extern char kerwan_textured_grid[] __asm__("D_E1_L03_001DC0A0");
#elif defined(VERSION_JP)
extern char kerwan_textured_grid[] __asm__("D_J_L03_001DC860");
#else
extern char kerwan_textured_grid[];
#endif

/* ---- Sea of Kerwan (994) ----
   A plane of 1680 by 1400 with moving pictures, at -24, under the whole level. That it is the sea is assumed: the ocean
   of Umbris has nearly the same code. */

/* Sets up its grid in its first frame, and draws it in each later one. */
void kerwan_ocean_update(Moby *moby) {
    switch (moby->state) {
        case MOBY_STARTS:
            setup_textured_grid(kerwan_textured_grid, 0.6666667f, 32);
            moby->state = MOBY_RUNS;
            moby->update_dist = 255;
            break;
        case MOBY_RUNS:
            AddDrawCallback(draw_grid_of_level, moby);
            break;
    }
}
/* ---- Garage door ---- */

typedef struct {
    u8 pad[1108];
    u8 collected[1]; /* 0x454: by Moby.save_id */
} LevelCollected;
extern LevelCollected kerwan_checkpoint_level_state;
extern s32 level_moby_killed[][64];

#define GARAGE_DOOR_RISE 4.0f

/* Moby.state of the garage door */
enum GarageDoorState { GARAGE_DOOR_CLOSED = 0, GARAGE_DOOR_OPENS = 1, GARAGE_DOOR_OPEN = 2 };

/* Garage door: rises by 4, 1 per second, once the save data say that the thing with its save_id was collected or
   destroyed. Its pvars hold the place where it started. */
void garage_door_update(struct Moby *m) {
    Vec4 *start = (Vec4 *)m->pvars;
    s16 idx;
    u16 id;

    switch (m->state) {
        case GARAGE_DOOR_CLOSED:
            start->q = ((Vec4 *)&m->pos)->q;
            id = m->save_id;
            idx = id;
            if (kerwan_checkpoint_level_state.collected[idx] == 0) {
                if (!((level_moby_killed[g_current_level_index][idx >> 5] >> (id & 31)) & 1))
                    return;
            }
            m->state = GARAGE_DOOR_OPENS;
            return;
        case GARAGE_DOOR_OPENS:
            m->pos.z += g_frame_time;
            if (start->f[2] + GARAGE_DOOR_RISE <= m->pos.z)
                m->state = GARAGE_DOOR_OPEN;
            return;
        case GARAGE_DOOR_OPEN:
            m->pos.z = start->f[2] + GARAGE_DOOR_RISE;
            return;
    }
}
INCLUDE_ASM("asm/overlays", func_L03_002DDE28);
INCLUDE_ASM("asm/overlays", func_L03_002DDED8);

/* A piece that falls (gravity 9.8 per second per second), turns in the air and fades until its time is over. Nothing
   stops it. Classes 1221 and 1222 of Kerwan, Umbris, Hoven and Quartu; nothing in C makes one. */
void falling_moby_update(Moby *moby) {
    float unused[4]; /* add_vectors adds to its second argument and leaves this one alone */
    struct FallingMobyVars *vars = (struct FallingMobyVars *)moby->pvars;
    vars->velocity.z = vars->velocity.z - g_frame_time_sq * 9.8f;
    add_vectors(unused, &moby->pos, &vars->velocity);
    moby->rot.x = FastAddRots(moby->rot.x, vars->spin.x);
    moby->rot.y = FastAddRots(moby->rot.y, vars->spin.y);
    moby->rot.z = FastAddRots(moby->rot.z, vars->spin.z);
    {
        float left = IntToFloat(vars->fade_timer);
        float total = IntToFloat(vars->fade_total);
        moby->alpha = truncate_float_to_s32(left * 255.0f / total);
    }
    if (fast_dec_timer(&vars->fade_timer) != 0) {
        DeleteMoby(moby);
    }
}
extern int kerwan_camera_descriptors MACRO_ADDR;

/* The second part of FixedCameraState */
typedef struct {
    char pad0[64];
    int unk_40; /* 0x50: only set to 0 */
    char pad1[8];
    float look_height; /* 0x5C: how far above the hero it looks */
} FixedCameraAim;

/* Camera.state_buf of a camera that stays at a place and turns to the hero */
typedef struct {
    float turn_velocity; /* 0x00 */
    float stiffness; /* 0x04 */
    float damping; /* 0x08 */
    float max_speed; /* 0x0C: 0 means no limit (camera_smooth_angle) */
    FixedCameraAim aim; /* 0x10 */
    char pad1[32];
    int unk_80; /* 0x80: only set to 0 */
} FixedCameraState;

/* The place, the angles and the CameraInfo of a camera, in the level's table */
#define CAMERA_DEF(index) ((char *)kerwan_camera_descriptors + ((index) << 5))
#define CAMERA_DEF_INFO(def) (*(char **)((def) + 28)) /* CameraDef.info */
#define CAMERA_INFO_LOOK_HEIGHT 24
#define CAMERA_INFO_VOLUME 12 /* CameraInfo.clip_volume */

/* When the camera becomes the current one: puts it where the level's table says, with the angles from there. */
void initialize_transform_state_from_level_table(Camera *cam) {
    float rot[4] __attribute__((aligned(16)));
    float matrix[16] __attribute__((aligned(16)));
    FixedCameraAim *aim = &((FixedCameraState *)cam->state_buf)->aim;
    FixedCameraState *state;
    char *def;
    int index;
    char *info;
    aim->look_height = 1.5f;
    aim->unk_40 = 0;
    ((FixedCameraState *)cam->state_buf)->unk_80 = 0;
    state = (FixedCameraState *)cam->state_buf;
    state->stiffness = 0.02f;
    state->damping = 0.1f;
    state->max_speed = 0;
    index = cam->def_index;
    def = CAMERA_DEF(index);
    info = CAMERA_DEF_INFO(def);
    if (index < 0) {
        raise_kernel_trap();
    } else {
        aim->look_height = *(float *)(info + CAMERA_INFO_LOOK_HEIGHT);
    }
    qcopy(&cam->pos, def);
    qcopy(rot, def + 16);
    euler_to_matrix(matrix, rot);
    qcopy(cam->basis, matrix);
    qcopy(&cam->basis[1], matrix + 4);
    qcopy(&cam->basis[2], matrix + 8);
    /* The direction at the start; nothing here reads it. */
    qcopy(cam->type_data, (char *)cam);
    cam->transition_state = CAMERA_TRANSITION_NONE;
}
extern float hero_pos[];
extern float kerwan_camera_view_up_axis[];

/* Each frame while it is the current one: turns softly to the hero, and makes the two other axes fit. */
void smooth_transform_orientation_toward_hero(Camera *cam) {
    float position[4] __attribute__((aligned(16)));
    float direction[4] __attribute__((aligned(16)));
    FixedCameraState *state = (FixedCameraState *)cam->state_buf;
    FixedCameraAim *aim = &state->aim;
    char *result;
    float angle, turn;
    qcopy(position, hero_pos);
    position[2] += aim->look_height;
    result = (char *)cam->type_data;
    FastVecSub(direction, position, &cam->pos);
    vec_scale_to_length(direction, direction, 1.0f);
    /* The angle between the two is 90 degrees less this. */
    angle = FastArcSin(FastVecDot(direction, cam->basis));
    turn = camera_smooth_angle(&state->turn_velocity, 0.0f, DEG(90) - angle, state->stiffness, state->damping,
                               state->max_speed);
    rotate_vector_by_scaled_angle_between_vectors(turn, (float *)cam->basis, (float *)result, direction, 1);
    vec_scale_to_length(result, cam->basis, 1.0f);
    qcopy(cam->basis, result);
    FastVecCross(&cam->basis[1], cam->basis, kerwan_camera_view_up_axis);
    vec_scale_to_length(&cam->basis[1], &cam->basis[1], 1.0f);
    FastVecCross(&cam->basis[2], &cam->basis[1], cam->basis);
}

/* May this camera take over from the current one? Yes while the hero is in its volume, unless the current one has the
   same priority or a higher one and does not let go. When the view is not in the volume yet, it goes there in a
   straight line, softly.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/gameplay_vendor_002de370.c, FUN_L03_002e8870. */
int evaluate_clip_volume_candidate(Camera *cam, Camera *current) {
    char *def = CAMERA_DEF(cam->def_index);
    char *info = CAMERA_DEF_INFO(def);
    CameraSystem *system;
    Camera *old;
    if (cam->activation != CAMERA_ACTIVATION_IN_CLIP_VOLUME)
        return 0;
    if (current != 0 && current->transition_state == CAMERA_TRANSITION_NONE && !(cam->priority > current->priority))
        return 0;
    if (is_point_in_cuboid(&g_hero.motion.pos, *(int *)(info + CAMERA_INFO_VOLUME)) != 0) {
        if (is_point_in_cuboid(kerwan_camera_pos, *(int *)(info + CAMERA_INFO_VOLUME)) != 0)
            return 1;
        system = (CameraSystem *)CAMERA_FROM(kerwan_camera_pos, pos, to_view);
        old = system->current;
        system->blend.next_kind = CAM_BLEND_LERP;
        old->transition_state = CAMERA_TRANSITION_BLEND;
        system->blend.lerp.pos_rate_cfg = 0.018f;
        system->blend.lerp.rot_rate_cfg = 0.018f;
        return 1;
    }
    return 0;
}

/* Each frame while it is the current one: lets go when the hero leaves its volume. The next camera then starts where it
   is. */
void look_at_hero_camera_leave_check(Camera *cam) {
    char *def = CAMERA_DEF(cam->def_index);
    char *info = CAMERA_DEF_INFO(def);
    if (cam->activation == CAMERA_ACTIVATION_IN_CLIP_VOLUME) {
        if (is_point_in_cuboid(&g_hero.motion.pos, *(int *)(info + CAMERA_INFO_VOLUME)) == 0) {
            cam->transition_state = CAMERA_TRANSITION_HANDOFF;
        }
    }
}
