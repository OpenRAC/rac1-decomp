/* What mobys need from frame to frame: their update, animations and the blend between two, random numbers, the ground
   under them, what a hit does, values that go softly to a goal, quaternions, paths, help messages, and the counts of
   gold bolts, gold weapons and skill points.
   mobyutil.cpp in the original source; text 0x213A78-0x2161E0. Name and boundary from the NTSC split of this game,
   mapped to PAL by matching function sizes -- see docs/history/decomp-progress.md. */

#include "enums/ground_type.h"
#include "common.h"
#include "structs/hero.h"
#include "structs/moby.h"
#include "callees.h"
#include "structs/records.h"
#include "structs/misc.h"
#include "game/math/fastfunc.h"
#include "data/executable.h"
#include "structs/collision.h"
#include "structs/cuboid.h"
#include "structs/hit_message.h"
#include "structs/hit_response.h"
#include "structs/knockback.h"
#include "structs/moby_anim.h"
#include "structs/path.h"
#include "structs/target_info.h"
#include "asm_functions/executable.h"
#include "game/moby/mobyfunc.h"
#include "game/ui/hud.h"
#include "game/ui/help.h"
#include "game/ui/vendor.h"
#include "core/libc/printf_rand.h"

extern float shadow_direction[] NOT_SDA; /* the way the shadows fall, of length 1 */

ASM_FUNC("asm/handwritten/text", func_00213A78);

LINKER_REMNANT("asm/remnants/text", func_00213BAC);

/* A class of the executable itself. */
typedef struct ResidentClassDefaults {
    int oclass; /* -1 ends the table */
    int update; /* address of its update function, 0 none */
    void **callbacks;
} ResidentClassDefaults;
extern ResidentClassDefaults resident_class_defaults[];

extern MobyClass *moby_class_resources[];
extern int resident_moby_class_count MACRO_ADDR;

/* Gives the class that is loaded next its update function and callbacks, from the table; a class that is not in it gets
   those of the last row, which are 0. In this build the last row is the only one.
   KEPT: reads resident_moby_class_count again at each use. */
void assign_moby_class_data(int oclass) {
    MobyClass *class;
    int i = 0;

    class = moby_class_resources[resident_moby_class_count];
    while (resident_class_defaults[i].oclass != -1 && resident_class_defaults[i].oclass != oclass) {
        i++;
    }
    moby_class_updates[resident_moby_class_count] = resident_class_defaults[i].update;
    if (class != 0) {
        moby_class_resources[resident_moby_class_count]->callbacks = resident_class_defaults[i].callbacks;
    }
}

LINKER_REMNANT("asm/remnants/text", func_00213C70);

extern Moby *visible_moby_list MACRO_ADDR;

/* Updates the mobys of the executable that are near enough: their animation, their update function and their bounds. */
void update_visible_resident_objects(void) {
    Moby *m;

    visible_moby_list = build_resident_visibility_list();
    m = visible_moby_list;
    if (m != 0) {
        while (1) {
            if ((s8)m->state < 0) { /* MOBY_GONE */
                m = m->next;
            } else {
                if (!(m->flags & MOBY_NO_ANIM)) {
                    advance_moby_animation(m);
                }
                /* KEPT: if (m->update) m->update(m); in assembly, as the original must have it: GCC leaves the two
                   delay slots empty only next to inline assembly. */
                {
                    int r;
                    __asm__ volatile("beq %1,$0,1f\n\tmove $4,%2\n\tjal $31,%1\n1:"
                                     : "=r"(r)
                                     : "r"(m->update), "r"(m)
                                     : "$4", "$31", "memory");
                }
                if (m->flags & MOBY_NO_BOUNDS) {
                    m = m->next;
                } else {
                    refresh_moby_spatial_bounds(m);
                    m = m->next;
                }
            }
            if (m == 0)
                break;
        }
    }
}

LINKER_REMNANT("asm/remnants/text", func_00213D10);

/* Starts a sequence at once, at `frame` (the last one when it is past the end).
   KEPT: reads the number of frames again through the class each time. */
void MobySetAnimation(Moby *m, int seq, int frame) {
    int nframes = m->pclass->seqs[seq]->nframes;

    m->seq = seq;
    if (frame >= nframes) {
        frame = nframes - 1;
    }
    m->frame = frame;
    m->next_frame = frame + 1;
    if (m->next_frame > m->pclass->seqs[seq]->nframes - 1) {
        m->next_frame = m->pclass->seqs[seq]->nframes - 1;
    }
    m->next_seq = seq;
    if (m->next_frame >= m->pclass->seqs[seq]->nframes) {
        m->next_frame = 0;
    }
    update_moby_animation_state(m);
    m->blend_rate = m->cur_frame_data->rate;
    m->anim_flags &= ~MOBY_ANIM_LOOPED;
}

extern VecQuad moby_blend_slot_poses[]; /* what Moby.frame_bsphere was when the pose was kept */

/* The moby is between two frames, or something works on single joints of it. */
#define ANIM_NOT_SETTLED(m) ((m)->anim_time > 0.025f || (m)->anim_slots != 0 || (m)->manips != 0)
#define MOBY_POSE_KEPT 255 /* Moby.seq: the pose is row Moby.frame of the kept ones */
/* With the number of the slot, for capture_moby_blend_pose: what is left out of the pose that it keeps. */
#define POSE_WITHOUT_MANIPS 0x100
#define POSE_WITHOUT_SLOTS 0x200

/* Goes softly to `frame` of a sequence, in `frames` frames. When the moby is between two frames it keeps its pose now,
   without what its anim slots and manipulators do, and blends from that. */
void MobyBlendAnimation(Moby *m, int seq, int frame, int frames) {
    int nframes = m->pclass->seqs[seq]->nframes;
    int slot;
    unsigned char old_seq;
    float rate;

    if (frame >= nframes) {
        frame = nframes - 1;
    }
    if (ANIM_NOT_SETTLED(m)) {
        slot = find_moby_blend_slot((int)m);
        if (slot >= 0) {
            capture_moby_blend_pose(m, slot | POSE_WITHOUT_MANIPS | POSE_WITHOUT_SLOTS);
            qcopy(&moby_blend_slot_poses[slot], &m->frame_bsphere);
            old_seq = m->seq;
            if (old_seq != MOBY_POSE_KEPT) {
                m->default_anim = old_seq;
            }
            m->seq = MOBY_POSE_KEPT;
            m->frame = slot;
        }
    }
    m->next_frame = frame;
    m->next_seq = seq;
    update_moby_animation_state(m);
    m->anim_speed = 1.0f;
    rate = 1.0f / IntToFloat(frames);
    m->anim_time = 0.0f;
    m->anim_flags = (unsigned char)(m->anim_flags & ~MOBY_ANIM_LOOPED);
    m->blend_rate = rate;
    m->loop_sound = m->pclass->seqs[seq]->loop_sound;
}

/* blend_moby_animation_ex flags */
#define BLEND_WITHOUT_MANIPS 1 /* the pose it keeps is without what the manipulators do */
#define BLEND_WITHOUT_SLOTS 2 /* and without the anim slots; if not, their part of the pose stays in it */
#define BLEND_ALWAYS_KEEP 4 /* keep the pose even when it is settled */

/* As MobyBlendAnimation, but `frame` is not checked, and BLEND_* flags say what to leave out of the pose. */
void blend_moby_animation_ex(Moby *m, int seq, int frame, int frames, int flags) {
    int slot;
    int pose;
    unsigned char old_seq;
    float rate;

    if (ANIM_NOT_SETTLED(m) || (flags & BLEND_ALWAYS_KEEP)) {
        slot = find_moby_blend_slot((int)m);
        if (slot >= 0) {
            pose = (flags & BLEND_WITHOUT_MANIPS) ? (slot | POSE_WITHOUT_MANIPS) : slot;
            capture_moby_blend_pose(m, (flags & BLEND_WITHOUT_SLOTS) ? (pose | POSE_WITHOUT_SLOTS) : pose);
            qcopy(&moby_blend_slot_poses[slot], &m->frame_bsphere);
            old_seq = m->seq;
            if (old_seq != MOBY_POSE_KEPT) {
                m->default_anim = old_seq;
            }
            m->seq = MOBY_POSE_KEPT;
            m->frame = slot;
        }
    }
    m->next_frame = frame;
    m->next_seq = seq;
    update_moby_animation_state(m);
    m->anim_speed = 1.0f;
    rate = 1.0f / IntToFloat(frames);
    m->anim_time = 0.0f;
    m->anim_flags = (unsigned char)(m->anim_flags & ~MOBY_ANIM_LOOPED);
    m->blend_rate = rate;
    m->loop_sound = m->pclass->seqs[seq]->loop_sound;
}

LINKER_REMNANT("asm/remnants/text", func_00214080);

/* A random number from 0 to count - 1. */
int random_integer_below(int count) {
    return ((rand() >> 16) & 0x7FFF) % count;
}

LINKER_REMNANT("asm/remnants/text", func_002140F0);

/* A random number from a up to b. */
float random_float_between(float a, float b) {
    int v = rand();
    float range = b - a;
    v = (v >> 16) & 0x7FFF;
    return a + (float)v * range * (1.0f / 32768.0f);
}

/* A random angle from -180 to 180 degrees. */
float random_angle_radians(void) {
    int v = ((rand() >> 16) & 4095) - 2048;
    return (float)v * DEG(180) * (1.0f / 2048.0f);
}

extern float random_angle_radians(void);
extern float random_float_between(float, float);
extern void BuildSphericalOffset(void *, float, float, float);

/* Writes an offset of random length between min and max, in a random direction. */
void random_spherical_offset(void *out, float min, float max) {
    float yaw = random_angle_radians();
    float pitch = random_angle_radians();

    BuildSphericalOffset(out, random_float_between(min, max), yaw, pitch);
}

/* From a (t = 0) to b (t = 1), slow at both ends. */
float cosine_interpolate(float a, float b, float t) {
    if (t == 0.0f) {
        return a;
    }
    if (t == 1.0f) {
        return b;
    }
    return a + (b - a) * ((1.0f - FastCos(t * DEG(180))) * 0.5f);
}

LINKER_REMNANT("asm/remnants/text", func_002142B8);

/* The height of the ground under a place, looking from `above` over it down to the bottom of the level; 0 when there is
   none. */
f32 probe_ground_height(Vec4 *pos, s32 flags, f32 above) {
    Vec4 bottom;
    Vec4 top;

    qcopy(&bottom, pos);
    bottom.f[2] = 0.01f;
    qcopy(&top, pos);
    top.f[2] = top.f[2] + above;
    if (coll_line_fix(&top, &bottom, flags | 2, 0, 0) != 0) {
        return ((Vec4 *)coll_hit_pos)->f[2];
    }
    return 0.0f;
}

LINKER_REMNANT("asm/remnants/text", func_002143D0);

extern int water_box_count MACRO_ADDR;
extern int local_surface_region_enabled MACRO_ADDR;
extern float local_surface_region_center_x[4] MACRO_ADDR; /* a flat round surface: x, y, height, radius */

/* The height of the surface (water) at a place, and its normal in `normal` when that is not 0: from the height map, or
   the round surface when the place is within it and half a metre of its height, or else the height of the place. */
float resolve_camera_surface_height(float *pos, void *normal) {
    float height;

    if (water_box_count != 0) {
        height = pos[2];
        if (get_water_height(&height, normal, pos[0], pos[1], height) != 0) {
            return height;
        }
    }
    if (local_surface_region_enabled != 0 && absolute_float(pos[2] - local_surface_region_center_x[2]) < 0.5f &&
        vec_distance_xy(pos, local_surface_region_center_x) < local_surface_region_center_x[3]) {
        if (normal != 0) {
            set_vector_unit_z(normal);
        }
        return local_surface_region_center_x[2];
    }
    if (normal != 0) {
        set_vector_unit_z(normal);
    }
    return pos[2];
}

LINKER_REMNANT("asm/remnants/text", func_00214538);

extern CollisionHit coll_output NOT_SDA;

#define COLL_SHADOW (COLL_NO_SHAPES | COLL_SKIPS_GROUND) /* what a shadow falls on */

/* Works out between which heights the shadow of a moby can fall (Moby.height_min and height_max, at most 4 apart): the
   ground on the side of the light, and the ground where the shadow of its top falls. Both 0 when there is no ground. */
void update_moby_shadow_range(Moby *m) {
    float dir[4];
    float middle[4];
    float from[4];
    float to[4];
    float far_ground;
    float ground;
    float max;
    CollisionHit *hit;

    qcopy(dir, shadow_direction);
    set_vector_length_xy(dir, dir, 1.0f);
    FastVecScale(middle, &m->bsphere, 1.0f / 1024.0f);
    qcopy(from, middle);
    from[0] -= dir[0] * m->bsphere.w * (0.75f / 1024.0f);
    from[1] -= dir[1] * m->bsphere.w * (0.75f / 1024.0f);
    qcopy(to, from);
    to[2] -= 8.0f;
    if (coll_line_fix(from, to, COLL_SHADOW, 0, 0) != 0) {
        qcopy(from, middle);
        hit = &coll_output;
        ground = hit->point.f[2];
        from[2] = from[2] + m->bsphere.w * (0.5f / 1024.0f);
        from[0] = from[0] + dir[0] * m->bsphere.w * (0.75f / 1024.0f);
        from[1] = from[1] + dir[1] * m->bsphere.w * (0.75f / 1024.0f);
        fast_vec_normalize(dir, dir, (from[2] - ground) / -dir[2]);
        FastVecAdd(to, from, dir);
        far_ground = ground;
        if (coll_line_fix(from, to, COLL_SHADOW, 0, 0) != 0) {
            far_ground = hit->point.f[2];
        }
        m->height_min = min_float(ground, far_ground) - 0.25f;
        max = max_float(ground, far_ground) + 0.25f;
        m->height_max = max;
        if (m->height_min + 4.0f < max) {
            m->height_max = m->height_min + 4.0f;
        }
    } else {
        m->height_min = 0.0f;
        m->height_max = 0.0f;
    }
}

LINKER_REMNANT("asm/remnants/text", func_00214770);

extern short blaster_damage_by_weight; /* KEPT: float[HIT_WEIGHTS]; `short` reads it from $gp */
extern unsigned char hit_response_table[][HIT_WEIGHTS]; /* HitResponse for each HitRow */
extern float hit_push_scales[][8]; /* for each weight, by HitMessage.kind */
extern unsigned char hero_globals_base[];
extern Hero g_hero_v __asm__("D_0013F450");
extern MobyTargetInfo *get_moby_target_info(Moby *);
extern Knockback *get_moby_knockback(Moby *);

/* What a hit does to a moby: returns a HitResponse, and writes a HitResult, the damage and the class of the weapon
   through the last pointers (damage and weapon may be 0). It depends on the kind and strength of the hit and the weight
   of the moby. Until hit_timer has ended the same weapon does nothing again, but the damage of a weak shot counts, and
   `flags` (HIT_AGAIN_*) can allow parts of the others.
   The push of the hit is changed too: by the weight (or `weight`, when that is not HIT_WEIGHT_OF_TARGET), and the
   wrench pushes away from the hero.
   BUG: without a moby it writes to `info` even when that is 0. */
int compute_hit_response(Moby *m, HitMessage *hit, MobyTargetInfo *info, unsigned int flags, int *result, float *damage,
                         int *weapon, int weight) {
    Vec4A away;
    Vec4A push;
    int row;
    int source_class;
    int response;
    unsigned int strength;

    *result = HIT_RESULT_NO_MOBY;
    if (weapon != 0)
        *weapon = -1;

    if (hit != 0 && hit->source != 0) {
        int oclass = ((Moby *)hit->source)->oclass;
        if ((oclass == MOBY_CLASS_BLASTER_SHOT || oclass == MOBY_CLASS_BLASTER) && info != 0)
            hit->damage = ((float *)&blaster_damage_by_weight)[info->weight];
    }

    if (m == 0) {
        if (info != 0) {
            info->hit_timer = 0;
            info->last_hit = -1;
        }
        info->hit_now = -1;
        *result = HIT_RESULT_NO_MOBY;
        return HIT_NOTHING;
    }
    if (info == 0) {
        info = get_moby_target_info(m);
        if (info == 0) {
            *result = HIT_RESULT_NO_MOBY;
            return HIT_NOTHING;
        }
    }
    if (weight == HIT_WEIGHT_OF_TARGET)
        weight = info->weight;

    if (hit == 0) {
        if (info != 0) {
            FastDecTimer(&info->hit_timer);
            info->hit_now = -1;
        }
        *result = HIT_RESULT_NONE;
        if (damage != 0)
            *damage = 0;
        return HIT_IGNORED;
    }

    if (hit->push.f[3] == HIT_PUSH_MARK) {
        FastVecScale(&hit->push, &hit->push, hit_push_scales[weight][hit->kind]);
        source_class = (u16)hit->source_class;
        hit->push.f[3] = HIT_PUSH_MARK;
        if (source_class == MOBY_CLASS_WRENCH) {
            Hero *hero = &g_hero_v;

            away.x = FastCos(fast_arc_tan(m->pos.x - hero->motion.pos.f[0], m->pos.y - hero->motion.pos.f[1]));
            away.y = FastSin(fast_arc_tan(m->pos.x - hero->motion.pos.f[0], m->pos.y - hero->motion.pos.f[1]));
            away.z = 1.0f;
            fast_vec_normalize(&away, &away, FastVecLength(&hit->push) * 0.7f);
            FastVecScale(&hit->push, &hit->push, 0.3f);
            FastVecAdd(&push, &hit->push, &away);
            *(Vec4A *)&hit->push = push;
            set_vector_length_xy((float *)&hit->push, (float *)&hit->push, 1.0f);
        }
    } else {
        if (hit->source == 0) {
            source_class = MOBY_CLASS_WRENCH;
            hit->kind = HIT_KIND_TOUCH;
        } else {
            source_class = ((Moby *)hit->source)->oclass;
            hit->kind = HIT_KIND_TOUCH;
        }
    }

    switch (hit->kind) {
        case HIT_KIND_WRENCH:
            if ((unsigned int)((u16)hit->source_class - 1) < 2) {
                *result = HIT_RESULT_HIT;
                row = HIT_ROW_HERO;
            } else {
                *result = HIT_RESULT_HIT;
                row = HIT_ROW_WRENCH;
            }
            break;
        case HIT_KIND_SHOT:
            if (hit->strength < 2) {
                *result = HIT_RESULT_HIT;
                row = HIT_ROW_WEAK_SHOT;
            } else if (hit->strength == 2) {
                *result = HIT_RESULT_HIT;
                row = HIT_ROW_MEDIUM_SHOT;
            } else {
                *result = HIT_RESULT_HIT;
                row = HIT_ROW_STRONG_SHOT;
            }
            break;
        case HIT_KIND_BOMB:
            if (hit->strength < 2) {
                *result = HIT_RESULT_HIT;
                row = HIT_ROW_BOMB;
            } else {
                *result = HIT_RESULT_HIT;
                row = HIT_ROW_STRONG_BOMB;
            }
            break;
        case HIT_KIND_BLAST:
            strength = hit->strength;
            if (strength < 2) {
                *result = HIT_RESULT_HIT;
                row = HIT_ROW_BLAST;
            } else if (strength < 3) {
                *result = HIT_RESULT_HIT;
                row = HIT_ROW_MEDIUM_BLAST;
            } else {
                /* This one always counts. */
                *result = HIT_RESULT_HIT;
                row = HIT_ROW_STRONG_BLAST;
                info->last_hit = -1;
                info->hit_timer = 0;
            }
            break;
        case HIT_KIND_4:
            *result = HIT_RESULT_HIT;
            row = HIT_ROW_KIND_4;
            break;
        case HIT_KIND_FIRE:
            if (hit->strength < 2) {
                *result = HIT_RESULT_FIRE;
                row = HIT_ROW_FIRE;
            } else {
                *result = HIT_RESULT_STRONG_FIRE;
                row = HIT_ROW_STRONG_FIRE;
            }
            break;
        case HIT_KIND_7:
            if (hit->strength < 2) {
                *result = HIT_RESULT_HIT;
                row = HIT_ROW_KIND_7;
            } else {
                *result = HIT_RESULT_HIT;
                row = HIT_ROW_STRONG_KIND_7;
            }
            break;
        default:
            *result = HIT_RESULT_HIT;
            row = HIT_ROW_WRENCH;
            break;
    }

    if (weapon != 0)
        *weapon = source_class;

    response = hit_response_table[row][info->weight];
    if (info->last_hit != source_class)
        info->hit_timer = 0;

    /* The timer has ended: the hit counts, and this is how long the same weapon does nothing now. */
    if (FastDecTimer(&info->hit_timer) != 0) {
        switch (row) {
            case HIT_ROW_HERO:
                info->hit_timer = scale_game_frame_count(37);
                break;
            case HIT_ROW_WRENCH:
                info->hit_timer = scale_game_frame_count(15);
                break;
            case HIT_ROW_FIRE:
                info->hit_timer = scale_game_frame_count(60);
                break;
            case HIT_ROW_STRONG_FIRE:
                if (hero_globals_base[0] != 0)
                    info->hit_timer = scale_game_frame_count(45);
                else
                    info->hit_timer = scale_game_frame_count(60);
                break;
            case HIT_ROW_WEAK_SHOT:
                info->hit_timer = scale_game_frame_count(60);
                break;
            default:
                info->hit_timer = scale_game_frame_count(30);
                break;
        }
    } else {
        switch (row) {
            case HIT_ROW_HERO:
            case HIT_ROW_WRENCH:
                if ((flags & HIT_AGAIN_WRENCH_MOVES) == 0)
                    response = HIT_IGNORED;
                if ((flags & HIT_AGAIN_WRENCH_COUNTS) == 0)
                    *result = HIT_RESULT_NONE;
                hit->damage = 0.0f;
                break;
            case HIT_ROW_FIRE:
                if ((flags & HIT_AGAIN_FIRE_MOVES) == 0)
                    response = HIT_IGNORED;
                if ((flags & HIT_AGAIN_FIRE_COUNTS) == 0)
                    *result = HIT_RESULT_NONE;
                hit->damage = 0.0f;
                break;
            case HIT_ROW_STRONG_FIRE:
                if ((flags & HIT_AGAIN_STRONG_FIRE_MOVES) == 0)
                    response = HIT_IGNORED;
                if ((flags & HIT_AGAIN_STRONG_FIRE_COUNTS) == 0)
                    *result = HIT_RESULT_NONE;
                hit->damage = 0.0f;
                break;
            case HIT_ROW_WEAK_SHOT:
                response = HIT_AGAIN_WEAK_SHOT;
                break;
            default:
                hit->damage = 0.0f;
                response = HIT_AGAIN;
                break;
        }
    }

    info->last_hit = source_class;
    info->hit_now = source_class;
    if (damage != 0)
        *damage = hit->damage;

    if (row == HIT_ROW_FIRE) {
        Knockback *knockback = get_moby_knockback(m);
        if (knockback != 0)
            knockback->burns = 1;
    } else {
        Knockback *knockback = get_moby_knockback(m);
        if (knockback != 0)
            knockback->burns = 0;
    }
    return response;
}

LINKER_REMNANT("asm/remnants/text", func_00214CF8);

/* Moves a value to a goal by at most `step`; returns how far it is from it then. */
float ApproachValue(float *value, float goal, float step) {
    float change = goal - *value;
    if (step < change) {
        change = step;
    } else if (change < -step) {
        change = -step;
    }
    *value = *value + change;
    return absolute_float(goal - *value);
}

LINKER_REMNANT("asm/remnants/text", func_00214D80);

/* Moves a value to a goal with a velocity that gains `accel` a frame up to max_speed, and brakes by `braking` in time
   to stop there. Returns what it moved by. KEPT: both absolute values of a test in variables of their own, so the calls
   stay in order. */
float ApproachWithVelocity(float *value, float *velocity, float goal, float accel, float braking, float max_speed) {
    float way = goal - *value;

    /* Not when it goes the wrong way, or is there. */
    if (*velocity * way >= 0.0f && way != 0.0f) {
        float stop_way = *velocity * *velocity / braking * 0.5f;

        if (absolute_float(way) < stop_way) {
            float next_way = absolute_float(way);
            next_way += absolute_float(*velocity);
            if (stop_way < next_way) {
                ApproachValue(velocity, 0.0f, braking);
            } else {
                ApproachValue(velocity, 0.0f, braking * 1.1f);
            }
        } else {
            float speed = square_root((braking + braking) * way);

            if (max_speed < speed) {
                speed = max_speed;
            }
            if (way < 0.0f) {
                ApproachValue(velocity, -speed, accel);
            } else {
                ApproachValue(velocity, speed, accel);
            }
        }
        {
            float way_left = absolute_float(way);
            float step = absolute_float(*velocity);

            if (step < way_left) {
                *value = *value + *velocity;
                return *velocity;
            }
            *value = goal;
            return way;
        }
    }
    ApproachValue(velocity, 0.0f, braking);
    *value += *velocity;
    return *velocity;
}

LINKER_REMNANT("asm/remnants/text", func_00214F50);

/* KEPT: the length as a float argument after the pointers. */
extern void fast_vec_normalize_r(f32 *, f32 *, f32) __asm__("func_001F9DC0");

/* Gives the three columns of a matrix (rows of 4 floats) length 1.
   KEPT: loops that count down and go on by pointer.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/math/vectors/normalize_vector_triplet.c, normalize_vector_triplet. */
void normalize_vector_triplet(f32 *matrix) {
    struct {
        f32 values[3];
        s32 pad;
    } column;
    f32 *base;
    f32 *src;
    f32 *dst;
    f32 value;
    s32 offset;
    s32 i;
    s32 next;
    s32 count;

    base = matrix;
    i = 0;
    do {
        next = i + 1;
        offset = i * 4;
        column.pad = 0;
        dst = column.values;
        src = (f32 *)((u8 *)base + offset);
        count = 2;
        do {
            value = *src;
            count--;
            src += 4;
            *dst = value;
            dst++;
        } while (count >= 0);
        fast_vec_normalize_r(column.values, column.values, 1.0f);
        dst = (f32 *)((u8 *)base + offset);
        src = column.values;
        count = 2;
        do {
            value = *src;
            count--;
            src++;
            *dst = value;
            dst += 4;
        } while (count >= 0);
        i = next;
    } while (i < 3);
}

LINKER_REMNANT("asm/remnants/text", func_00215038);

/* The block of a moby about hits and aiming, 0 when it has none.
   KEPT: the goto into the first return. */
MobyTargetInfo *get_moby_target_info(Moby *m) {
    if (m == 0) {
    none:
        return 0;
    }
    if ((m->flags & MOBY_HAS_BLOCKS) == 0) {
        goto none;
    }
    return ((MobyBlocks *)m->pvars)->info;
}

/* The block of a moby about how a hit throws it, 0 when it has none.
   KEPT: the goto into the first return. */
Knockback *get_moby_knockback(Moby *m) {
    if (m == 0) {
    none:
        return 0;
    }
    if ((m->flags & MOBY_HAS_BLOCKS) == 0) {
        goto none;
    }
    return ((MobyBlocks *)m->pvars)->knockback;
}

LINKER_REMNANT("asm/remnants/text", func_002150A8);

/* Which axis comes after each: 1, 2, 0. */
typedef struct {
    int next[3];
} QuatNext;

extern QuatNext matrix_to_quaternion_next_axis_table;

/* Makes a quaternion (x, y, z, w) of a rotation matrix (rows of 4 floats), with Shoemake's method: from the sum of the
   diagonal when that is above 0, else from the largest number on it. */
void matrix_to_quaternion(float *quat, float (*matrix)[4]) {
    QuatNext axes = matrix_to_quaternion_next_axis_table;
    float mat[3][3];
    float trace;
    float s;
    int i, j, k;

    trace = matrix[0][0] + matrix[1][1] + matrix[2][2];
    if (trace > 0.0f) {
        s = square_root(trace + 1.0f);
        quat[3] = s * 0.5f;
        s = 0.5f / s;
        quat[0] = (matrix[2][1] - matrix[1][2]) * s;
        quat[1] = (matrix[0][2] - matrix[2][0]) * s;
        quat[2] = (matrix[1][0] - matrix[0][1]) * s;
    } else {
        mat[0][0] = matrix[0][0];
        mat[0][1] = matrix[0][1];
        mat[0][2] = matrix[0][2];
        mat[1][0] = matrix[1][0];
        mat[1][1] = matrix[1][1];
        mat[1][2] = matrix[1][2];
        mat[2][0] = matrix[2][0];
        mat[2][1] = matrix[2][1];
        mat[2][2] = matrix[2][2];
        i = 0;
        if (mat[1][1] > mat[0][0]) {
            i = 1;
        }
        if (mat[2][2] > mat[i][i]) {
            i = 2;
        }
        j = axes.next[i];
        k = axes.next[j];
        s = square_root(mat[i][i] - (mat[j][j] + mat[k][k]) + 1.0f);
        quat[i] = s * 0.5f;
        if (s != 0.0f) {
            s = 0.5f / s;
        }
        quat[3] = (mat[k][j] - mat[j][k]) * s;
        quat[j] = (mat[j][i] + mat[i][j]) * s;
        quat[k] = (mat[k][i] + mat[i][k]) * s;
    }
}

/* Makes a quaternion of the rotation of a matrix, which must have no scale. The matrix stays as it is: its rows are
   copied out and back. */
void extract_matrix_rotation_quaternion(float *quat, void *matrix) {
    float rotation[4][4];
    copy_matrix_rotation(rotation, matrix);
    matrix_to_quaternion(quat, rotation);
    copy_matrix3x4(matrix, rotation);
}

LINKER_REMNANT("asm/remnants/text", func_00215378);

/* Makes the quaternion of a turn around an axis of length 1. */
void build_quaternion_from_axis_angle(float *quat, void *axis, float angle) {
    float half = angle * 0.5f;

    FastVecScale(quat, axis, FastSin(half));
    quat[3] = FastCos(half);
}

/* Aligned, so a copy of it is four of 16 bytes. */
typedef struct {
    float m[4][4];
} __attribute__((aligned(16))) Mtx44;

/* Reads the three angles of a rotation matrix: the one around z from its first row, then takes that turn out of the
   matrix, then y in the same way, then x from the second row. */
void matrix_to_euler(Mtx44 *matrix, float *rot) {
    float undo[16];
    Mtx44 m;
    float angles[4];
    float x;
    float y;
    float z;

    m = *matrix;
    clear_vector(m.m[3]);
    m.m[3][3] = 1.0f;
    z = fast_arc_tan(m.m[0][0], m.m[0][1]);
    angles[0] = 0.0f;
    angles[1] = 0.0f;
    angles[2] = -z;
    euler_to_matrix(undo, angles);
    multiply_matrix(&m, undo, &m);
    y = fast_arc_tan(m.m[0][0], -m.m[0][2]);
    angles[0] = 0.0f;
    angles[2] = 0.0f;
    angles[1] = -y;
    euler_to_matrix_ee(undo, angles);
    multiply_matrix(&m, undo, &m);
    x = fast_arc_tan(m.m[1][1], m.m[1][2]);
    angles[1] = 0.0f;
    angles[0] = -x;
    angles[2] = 0.0f;
    rot[2] = z;
    rot[1] = y;
    rot[0] = x;
}

/* Padding: the next function starts at a multiple of 16. */
__asm__(".section .text\n\tnop\n\tnop\n\tnop\n");

LINKER_REMNANT("asm/remnants/text", func_00215518);

extern LevelCuboid *resident_cuboids MACRO_ADDR;

/* Is a place in a box of the level? Not when the number is -1. */
int is_point_in_cuboid(void *pos, int number) {
    float offset[4];
    float in_box[4];
    LevelCuboid *cuboid;

    if (number == -1) {
        return 0;
    }
    cuboid = &resident_cuboids[number];
    FastVecSub(offset, pos, &cuboid->pos);
    offset[3] = 0.0f;
    transform_vector_by_basis(in_box, offset, cuboid->inverse);
    if (in_box[0] >= -1.0f && in_box[0] <= 1.0f && in_box[1] >= -1.0f && in_box[1] <= 1.0f && in_box[2] >= -1.0f &&
        in_box[2] <= 1.0f) {
        return 1;
    }
    return 0;
}

LINKER_REMNANT("asm/remnants/text", func_00215648);

/* Turns a vector by a quaternion: quat * vector * the opposite of quat. */
void rotate_vector_by_quaternion(void *out, void *vector, float *quat) {
    float opposite[4];
    float v[4];
    float half_done[4];

    FastVecScale(opposite, quat, -1.0f);
    opposite[3] = quat[3];
    qcopy(v, vector);
    v[3] = 0.0f;
    multiply_quaternions(half_done, quat, v);
    multiply_quaternions(out, half_done, opposite);
}

/* Turns a vector around an axis of any length. */
void rotate_vector_around_axis(void *out, void *vector, void *axis, float angle) {
    float quat[4];

    if (absolute_float(angle) < 0.00001f) {
        qcopy(out, vector);
        return;
    }
    fast_vec_normalize(quat, axis, 1.0f);
    build_quaternion_from_axis_angle(quat, quat, angle);
    rotate_vector_by_quaternion(out, vector, quat);
}

LINKER_REMNANT("asm/remnants/text", func_00215788);

extern float frame_scale MACRO_ADDR;
extern float g_frame_scale_sq MACRO_ADDR;
extern float inv_frame_scale MACRO_ADDR;
extern float g_frame_time MACRO_ADDR;
extern float g_frame_time_sq MACRO_ADDR;
extern float g_frame_time_cube MACRO_ADDR;
extern int frame_scale_fifths MACRO_ADDR;
extern float frame_delta_time MACRO_ADDR;
extern int pal_mode MACRO_ADDR;

/* Sets what depends on the frames per second: 60 (pal 0) or 50. Speeds are made for 60 and times frame_scale. */
void set_video_timing(int pal) {
    if (pal == 0) {
        pal_mode = 0;
        frame_scale = 1.0f;
        g_frame_scale_sq = 1.0f;
        inv_frame_scale = 1.0f;
        g_frame_time = 1.0f / 60.0f;
        g_frame_time_sq = 0.000277777784503996372222900390625f;
        g_frame_time_cube = 0.00000462962952951784245669841766357421875f;
        frame_scale_fifths = 5;
        frame_delta_time = 1.0f / 60.0f;
    } else {
        pal_mode = 1;
        frame_scale = 1.2f;
        g_frame_scale_sq = 1.44f;
        inv_frame_scale = 1.0f / 1.2f;
        g_frame_time = 0.02000000141561031341552734375f;
        g_frame_time_sq = 0.00040000001899898052215576171875f;
        g_frame_time_cube = 0.0000079999999798019416630268096923828125f;
        frame_scale_fifths = 6;
        frame_delta_time = 0.02f;
    }
}

LINKER_REMNANT("asm/remnants/text", func_002158E0);

extern int truncate_float_to_s32(float);

/* Packs x, y and z into a byte each (127 is 0), and the scale they share into the fourth: 1 to 255 ten-thousandths, so
   numbers up to about 3.2 fit. */
void pack_vector_xyz_with_shared_scale(float *v, int *out) {
    float bytes[4];
    float x = absolute_float(v[0]);
    float largest = absolute_float(v[1]);
    float z = absolute_float(v[2]);
    float max;
    int scale;
    float factor;

    if (largest < x) {
        largest = x;
    }
    max = (z < largest) ? largest : z;
    scale = truncate_float_to_s32(max * 10000.0f / 63.0f);
    scale = (scale < 256) ? scale : 255;
    if (scale <= 0) {
        scale = 1;
    }
    bytes[3] = (float)scale;
    factor = 1.0f / (bytes[3] * 0.0001f);
    bytes[0] = v[0] * factor + 127.0f;
    bytes[1] = v[1] * factor + 127.0f;
    bytes[2] = v[2] * factor + 127.0f;
    *out = FastVectorToPackedChars(bytes);
}

typedef float FVec4[4] __attribute__((aligned(16)));

/* The opposite of pack_vector_xyz_with_shared_scale. */
void unpack_vector_xyz_with_shared_scale(float *out, int *packed) {
    float v[4];
    FVec4 zero = {0};
    float scale;

    zero[0] = 127.0f;
    zero[1] = 127.0f;
    zero[2] = 127.0f;
    FastVectorFromPackedChars(v, *packed);
    scale = v[3] * 0.0001f;
    FastVecSub(v, v, zero);
    FastVecScale(out, v, scale);
}

/* Rounds a number to some places after the point. Only right for numbers from 0 up. */
float round_float_to_decimal_places(int places, float value) {
    int power = 1;
    float scale;

    if (places > 0) {
        do {
            places--;
            power *= 10;
        } while (places != 0);
    }
    scale = (float)power;
    value += 1.0f / (scale + scale);
    value *= scale;
    value = (float)truncate_float_to_s32(value);
    return value / scale;
}

/* Is this the one frame in which the animation of a moby reaches `frame`? */
int moby_anim_passes_frame(Moby *m, float frame) {
    float now = get_moby_anim_frame(m);
    float past = round_float_to_decimal_places(4, now - frame);
    float step = round_float_to_decimal_places(4, m->anim_speed * m->blend_rate);

    if (frame <= now && past < step) {
        return 1;
    }
    return 0;
}

LINKER_REMNANT("asm/remnants/text", func_00215BA8);

/* An offset of a length in a direction: yaw around z, pitch up.
   KEPT: both angles first, then the products. */
void BuildSphericalOffset(void *offset, float length, float yaw, float pitch) {
    float *out = (float *)offset;

    out[0] = FastCos(yaw) * length * FastCos(pitch);
    out[1] = FastSin(yaw) * length * FastCos(pitch);
    out[2] = FastSin(pitch) * length;
}

LINKER_REMNANT("asm/remnants/text", func_00215CA0);

/* sample_camera_path flags */
#define PATH_NO_ROTATION 1

/* Where something is on a path: at t = 2.5 halfway between points 2 and 3. Also its rotation, from the directions of
   this piece and the next, with the w of the points as roll, unless flags has PATH_NO_ROTATION. A path that does not go
   round (loops = 0) ends at its last point. */
void sample_camera_path(LevelPath *path, int loops, void *pos, float *rot, int flags, float t) {
    Vec4A from;
    Vec4A to;
    Vec4A after;
    Vec4A way;
    int i;
    int next;
    int next2;
    int at_end = 0;
    float part;
    float yaw;
    float pitch;
    float next_yaw;
    float next_pitch;
    float roll;
    float next_roll;

    i = truncate_float_to_s32(t);
    if (!loops && i >= path->count - 2) {
        i = path->count - 2;
        at_end = 1;
    }
    part = t - (float)i;
    if (at_end && part > 1.0f) {
        part = 1.0f;
    }
    next = i + 1;
    next2 = i + 2;
    if (next2 >= path->count) {
        next = next % path->count;
        next2 = next2 % path->count;
    }
    next_roll = 0.0f;
    qcopy(&from, &path->points[i]);
    qcopy(&to, &path->points[next]);
    lerp_vector(pos, &from, &to, part);
    if (flags & PATH_NO_ROTATION) {
        return;
    }
    FastVecSub(&way, &to, &from);
    yaw = fast_arc_tan(way.x, way.y);
    pitch = fast_arc_tan(vector_length_xy(&way), way.z);
    roll = from.w;
    if (at_end) {
        next_yaw = yaw;
        next_pitch = pitch;
        roll = 0.0f;
    } else {
        qcopy(&after, &path->points[next2]);
        FastVecSub(&way, &after, &to);
        next_yaw = fast_arc_tan(way.x, way.y);
        next_pitch = fast_arc_tan(vector_length_xy(&way), way.z);
        next_roll = to.w;
    }
    rot[0] = 0.0f;
    rot[1] = -FastAddRots(FastSubRots(next_pitch, pitch) * part, pitch);
    rot[2] = FastAddRots(FastSubRots(next_yaw, yaw) * part, yaw);
    rot[3] = -FastAddRots(FastSubRots(next_roll, roll) * part, roll);
}

LINKER_REMNANT("asm/remnants/text", func_00215F20);

extern int help_message_keepalive MACRO_ADDR;
extern int help_message_owner MACRO_ADDR;
extern int help_message_id MACRO_ADDR;

/* Shows a help message for `owner` (0 takes it away), unless another owner has one now. Each owner has to ask again
   every frame or two, or the message goes. Returns 2 when the owner had it already, 1 when it has it now, else 0. */
int try_set_help_message(int owner, int text) {
    int owner_now = help_message_owner;

    if (owner_now == owner) {
        if (text != 0) {
            copy_text_to_shared_buffer(msg_string(text));
        }
        help_message_id = text;
        help_message_keepalive = 2;
        return 2;
    }
    if (owner_now == 0) {
        if (text != 0) {
            copy_text_to_shared_buffer(msg_string(text));
        }
        help_message_owner = owner;
        help_message_keepalive = 2;
        help_message_id = text;
        return 1;
    }
    return 0;
}

/* As try_set_help_message, but takes the place of the message of another owner; returns 3 then. */
int force_help_message(int owner, int text) {
    int shown = try_set_help_message(owner, text);
    if (shown != 0) {
        return shown;
    }
    if (text != 0) {
        copy_text_to_shared_buffer(msg_string(text));
    }
    help_message_owner = owner;
    help_message_keepalive = 2;
    help_message_id = text;
    return 3;
}

#define SAVED_LEVELS 20
#define GOLD_BOLTS 40
#define GOLD_BOLTS_PER_LEVEL 4
#define GOLD_WEAPONS 10
#define GOLD_WEAPON_PRICE 4 /* gold bolts */

/* How many gold bolts the player still has, 0 to 40. */
int count_unspent_gold_bolts(void) {
    int found = count_gold_bolts();
    int weapons = count_gold_weapons();
    int left = found - weapons * GOLD_WEAPON_PRICE;
    if (left < 0)
        left = 0;
    return (left < GOLD_BOLTS + 1) ? left : GOLD_BOLTS;
}

extern unsigned char gold_bolts_collected[];

/* How many gold bolts the player found, 0 to 40. */
int count_gold_bolts(void) {
    int count = 0;
    int level;
    for (level = 0; level < SAVED_LEVELS; level++) {
        unsigned char *found = &gold_bolts_collected[level * GOLD_BOLTS_PER_LEVEL];
        int left;
        for (left = GOLD_BOLTS_PER_LEVEL - 1; left >= 0; left--) {
            if (*found != 0)
                count = count + 1;
            found++;
        }
    }
    if (count < 0)
        count = 0;
    return (count < GOLD_BOLTS + 1) ? count : GOLD_BOLTS;
}

extern unsigned char gold_weapon_purchased[];
#define ITEMS 37

/* How many gold weapons the player bought, 0 to 10. */
int count_gold_weapons(void) {
    int count = 0;
    int item;
    for (item = 0; item < ITEMS; item++) {
        if (gold_weapon_purchased[item] != 0)
            count = count + 1;
    }
    if (count < 0)
        count = 0;
    return (count < GOLD_WEAPONS + 1) ? count : GOLD_WEAPONS;
}

extern unsigned char gSkillPoints[];

#define SKILL_POINTS 30
#define SKILL_POINT_FLAGS 32

/* How many skill points the player has, 0 to 30. */
int count_skill_points(void) {
    int count = 0;
    int i;
    for (i = 0; i < SKILL_POINT_FLAGS; i++) {
        if (gSkillPoints[i] != 0)
            count = count + 1;
    }
    if (count < 0)
        count = 0;
    return (count < SKILL_POINTS + 1) ? count : SKILL_POINTS;
}
