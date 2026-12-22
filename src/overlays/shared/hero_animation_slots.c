/* The hero's basic parts, that all the states share. In the order of the file: looking for ledges and rails; the item
   slots, and picking a target; the animations of an item in use; the mobys of the items, and changing them; playing as
   Clank or somebody else; hits; the frame of the hero; and moving: stick, turning, speed, walls, ground and gravity.
   How the items work as a whole is in docs/game/hero_items.md. Starts at 0x0020CDF0 (was help_0020CDF0.c). */
#include "common.h"
#include "callees.h"
#include "include_asm.h"
#include "enums/item_id.h"
#include "structs/vector.h"
#include "structs/hero.h"
#include "structs/target_info.h"
#include "structs/moby_anim.h"
#include "structs/camera.h"
#include "structs/item_def.h"
#include "structs/hit_message.h"
#include "structs/pad.h"
#include "game/moby/mobyutil.h"
#include "overlays/shared/hero_idle_and_animation.h"
#include "overlays/shared/morphoray_chicken_and_drones.h"
#include "asm_functions/shared_levels.h"
#include "data/executable.h"
#include "data/shared_levels.h"
#include "game/render/draw.h"
#include "game/math/fastfunc.h"
#include "game/ui/hud.h"
#include "game/system/loaders.h"
#include "overlays/shared/moby_ground_collision.h"
#include "structs/collision.h"
#include "structs/hero_views.h"
#include "enums/moby_class.h"
#include "enums/level.h"
#include "enums/hero_state.h"
#include "asm_functions/executable.h"
#include "game/moby/mobyfunc.h"
#include "overlays/shared/hero_mapped_animations.h"
#include "overlays/shared/moby_path_and_manipulators.h"
#include "overlays/shared/hero_steering_and_tilt.h"
#include "overlays/shared/moby_frame_packet.h"
#include "overlays/shared/bolts_and_wrench.h"
#include "overlays/shared/hero_vehicle_and_collision.h"
#include "overlays/shared/visibomb_and_pyrocitor.h"
#include "overlays/shared/hero_water_and_ground_motion.h"
#include "structs/hero_speed_step.h"
#include "enums/ground_type.h"
#include "enums/text_id.h"
#include "structs/records.h"
#include "structs/help.h"
#include "structs/music.h"
#include "enums/cheat.h"
#include "structs/voice.h"
#include "enums/hero_anim.h"
#include "enums/game_mode.h"
#include "structs/level_rail.h"

extern CollisionHit coll_hit_result;
extern Hero g_hero;
extern u8 hero_pos[];
extern char hero_motion_rotation_for_local_pivot[];
extern char hero_basis[];
extern char hero_displacement[];
extern char hero_gravity_dir[];
extern u8 hero_velocity[];
extern int pad0_pressed;
extern int pad_held;

/* ---- Ledges and rails ---- */

/* Moves v on the ground by twice r, in direction ang. */
static inline void circle_offset(Vec4 *v, f32 ang, f32 r) {
    r += r;
    v->f[0] += FastCos(ang) * r;
    v->f[1] += FastSin(ang) * r;
}

/* Whether there is a ledge in front of pos that the hero can grab. It takes a flat top (at most 20 degrees steep) that
   is high enough above the ground and in reach, a wall under it that the hero faces within 30 degrees (*dir is the way
   they look), and an edge at most 2.4 from the top point that was found. The numbers are in locals because retail loads
   each one once.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/ui/help/0020c758.c, FUN_L00_0020c758. */
int probe_hero_ledge_edge(Vec4 *pos, f32 *dir){
#define HERO_LEVEL 0
#include "overlays/shared/hero_features.h"
#include "overlays/shared/hero_ledge_edge.inc"
#undef HERO_LEVEL
}

extern s32 level_rail_count MACRO_ADDR;
extern LevelRail *level_rails MACRO_ADDR;

/* Looks for a rail that passes near from, and takes the first one it finds, not the nearest. *point gets the nearest
   point on it, *rail the rail, *segment and *frac where on it that is, and *loops whether the rail is a ring. skip is a
   rail to leave out, only the one rail to look at (0 for none). */
int nearest_rail_point(Vec4 *from, Spline **rail, Vec4 *point, s32 *segment, f32 *frac, s32 *loops, Spline *skip,
                       Spline *only){
#define HERO_LEVEL 0
#include "overlays/shared/hero_features.h"
#include "overlays/shared/hero_nearest_rail.inc"
#undef HERO_LEVEL
}

extern u8 gHaveGrindboots NOT_SDA;
extern s32 g_current_level_index MACRO_ADDR;

/* Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/ui_help_0020c758.c, FUN_L00_0020cf58. */
/* Looks for a rail under the hero to grind on. grind_rail says whether there is one, and the rail_ fields where. On
   three levels a rail counts only near its start: the places below. The hero must stand, run or fall, or fall from a
   jump or toward the next rail. */
void find_grind_rail(void) {
    Vec4 place, place_2, place_3; /* place is also the point on the rail, place_2 where the hero is */
    Spline *rail;
    s32 segment, loops;
    f32 frac;
    s32 mode;
    f32 height;
    if (gHaveGrindboots == 0)
        return;
    g_hero.grind_rail = 0;
    if (g_hero.rail_grab_lockout != 0)
        return;
    if (g_current_level_index == LEVEL_KALEBO3) {
        place.q = 0;
        place.f[0] = 115.0f;
        place.f[1] = 264.0f;
        place.f[2] = 133.0f;
        if (12.0f < fast_vec_dist(&g_hero.motion.pos, &place)) {
            place_2.q = 0;
            place_2.f[0] = 257.0f;
            place_2.f[1] = 301.0f;
            place_2.f[2] = 128.0f;
            if (12.0f < fast_vec_dist(&g_hero.motion.pos, &place_2))
                return;
        }
    } else if (g_current_level_index == LEVEL_OLTANIS) {
        place.q = 0;
        place.f[0] = 157.0f;
        place.f[1] = 265.0f;
        place.f[2] = 51.0f;
        if (12.0f < fast_vec_dist(&g_hero.motion.pos, &place)) {
            place_2.q = 0;
            place_2.f[0] = 162.0f;
            place_2.f[1] = 341.0f;
            place_2.f[2] = 48.0f;
            if (12.0f < fast_vec_dist(&g_hero.motion.pos, &place_2)) {
                place_3.q = 0;
                place_3.f[0] = 308.0f;
                place_3.f[1] = 104.0f;
                place_3.f[2] = 69.0f;
                if (12.0f < fast_vec_dist(&g_hero.motion.pos, &place_3))
                    return;
            }
        }
    } else if (g_current_level_index == LEVEL_BLARG) {
        place.q = 0;
        place.f[0] = 177.0f;
        place.f[1] = 304.0f;
        place.f[2] = 143.0f;
        if (14.0f < fast_vec_dist(&g_hero.motion.pos, &place))
            return;
    }
    mode = g_hero.state.control_mode;
    if (mode != HERO_MODE_FALL && mode != HERO_MODE_IDLE && mode != HERO_MODE_RUN) {
        /* From rail to rail: the hero is off the first one already, or it ended. */
        if ((u32)(g_hero.state.current - HERO_STATE_GRIND_JUMP) < 2 &&
            (g_hero.rail_off_frames != 0 || g_hero.rail_gap_jump != 0)) {
        } else {
            if (mode != HERO_MODE_JUMP)
                return;
            if (g_hero.past_jump_apex == 0 && g_hero.rail_catch_grace == 0)
                return;
        }
    }
    *(VecQuad *)&place_2 = *(VecQuad *)&g_hero.motion.pos; /* KEPT: copied with .q or qcopy, the registers change */
    if (!nearest_rail_point(&place_2, &rail, &place, &segment, &frac, &loops, 0, 0))
        return;
    if (g_hero.state.current == HERO_STATE_GRIND_JUMP && g_hero.rail_gap_jump != 0 && rail == g_hero.rail_spline)
        return;
    /* The rail must be close under the feet, or a little over them. */
    height = g_hero.motion.pos.f[2] - place.f[2];
    if (!(-0.5f < height))
        return;
    if (!(height < 0.57f) && g_hero.rail_catch_grace == 0)
        return;
    qcopy(&g_hero.rail_point, &place);
    g_hero.rail_spline = rail;
    g_hero.rail_segment = segment;
    g_hero.rail_seg_frac = frac;
    g_hero.rail_spline_loops = loops;
    g_hero.grind_rail = 1;
}

/* Where the hands are when the hero reaches up: a little in front of the hero, over the head. */
void get_hero_overhead_hand_pos(float *out) {
    transform_hero_local_offset_to_world(out, 0.3f, 0.0f, 1.34f);
}
extern char hero_globals_base[];

/* Looks for a rail to grab with the hands, while the hero goes up in a jump or falls: one at most 0.7 above the hands
   and 0.4 below them. Square reaches up to 1.2. */
void find_hanging_rail(void) {
    Vec4 hands;
    Vec4 point;
    Spline *rail;
    int segment;
    float frac;
    int loops;
    struct Hero *hero = &g_hero;
    struct Hero *found;
    char *grab_point;
    int control_mode;
    float height;
    float lowest;

    hero->grab_rail_found = 0;
    if (hero->rail_grab_cooldown == 0) {
        get_hero_overhead_hand_pos(hands.f);
        control_mode = hero->state.control_mode;
        if ((control_mode == HERO_MODE_JUMP && hero->past_jump_apex == 0) || control_mode == HERO_MODE_FALL) {
            if (nearest_rail_point(&hands, &rail, &point, &segment, &frac, &loops, 0, 0)) {
                height = hands.f[2] - point.f[2];
                lowest = -0.7f;
                if (pad0_pressed & PAD_SQUARE)
                    lowest = -1.2f;
                if (lowest < height && height < 0.4f) {
                    grab_point = hero_globals_base + 5117; /* KEPT: Hero.grab_rail_point; the hero goes from it */
                    qcopy(grab_point, &point);
                    found = (struct Hero *)(grab_point - 1504);
                    found->zipline_spline = rail;
                    found->zipline_segment = segment;
                    found->zipline_seg_frac = frac;
                    found->zipline_loops = loops;
                    found->grab_rail_found = 1;
                }
            }
        }
    }
}

/* ---- Item slots, and what the hero aims at ---- */

/* The hero moved up by i slots: its items[0] is items[i]. KEPT: items[i] adds in another order. */
#define HERO_AT_SLOT(hero, i) ((Hero *)((char *)(hero) + (i) * sizeof(HeroItemSlot)))

/* The moby of the item in slot i (0 the hand, 1 feet, 2 head, 3 back), or 0 while the slot is empty or changes. */
char *hero_slot_moby(int i) {
    Hero *hero = HERO_AT_SLOT(&g_hero, i);

    if (hero->items[0].state == HERO_ITEM_READY) {
        return (char *)hero->items[0].moby;
    }
    return 0;
}

/* The moby of the item in the hero's hand, also while it changes. */
int Hero_GetSlotMoby(Hero *hero) {
    return (int)hero->items[0].moby;
}

/* The item in slot i (ITEM_*), or -1 while the slot is empty or changes. */
int hero_slot_item_id(int i) {
    Hero *hero = HERO_AT_SLOT(&g_hero, i);

    if (hero->items[0].state == HERO_ITEM_READY) {
        return hero->items[0].item_id;
    }
    return -1;
}
extern int hero_slot_item_id(int);

/* Whether slot i holds one of the gloves that throw: Bomb, Mine, Doom or Decoy. This test and the two after it pick the
   items that the hero wears: they bend with the hero's own joints (update_hero_item_mobys). */
int is_glove_in_slot(int i) {
    int item = hero_slot_item_id(i);

    if (item == ITEM_MINE_GLOVE || item == ITEM_BOMB_GLOVE || item == ITEM_GLOVE_OF_DOOM || item == ITEM_DECOY_GLOVE) {
        return 1;
    }
    return 0;
}
/* Whether slot i holds something for the head: the Sonic Summoner, the O2 Mask or the Pilot's Helmet. */
int is_headgear_in_slot(int i) {
    int item = hero_slot_item_id(i);

    if (item >= ITEM_SONIC_SUMMONER && item <= ITEM_PILOTS_HELMET) {
        return 1;
    }
    return 0;
}
/* Whether slot i holds the Magneboots or the Grindboots. */
int are_boots_in_slot(int i) {
    int item = hero_slot_item_id(i);

    if (item >= ITEM_MAGNEBOOTS && item <= ITEM_GRINDBOOTS) {
        return 1;
    }
    return 0;
}
/* Whether the hero is in the water (swimming, hurt there or drowning) or dying in HERO_STATE_DYING_UNDERWATER: the
   items stay away then. */
int is_hero_in_water_or_dying(void) {
    struct Hero *h = &g_hero;

    if ((h->state.control_mode >= HERO_MODE_SWIM && h->state.control_mode <= HERO_MODE_WATER_SURFACE) ||
        h->state.current == HERO_STATE_DROWN || h->state.current == HERO_STATE_DYING_UNDERWATER ||
        h->state.current == HERO_STATE_SWIM_HURT || h->state.current == HERO_STATE_WATER_SURFACE_HURT) {
        return 1;
    }
    return 0;
}

/* The sequence that anim stands for: 255 is the one that the moby goes back to by itself. */
int resolve_moby_animation_id(Moby *moby, int anim) {
    if (anim == 255) {
        anim = moby->default_anim;
    }
    return anim;
}

/* Whether the arms leave hero animation anim alone, because it would point the item the wrong way. They then hold the
   item as when the hero stands still, turned by *pitch: up in the later part of a high jump and
   when running on ice, where the hero leans over (assumed). */
int hero_get_state_aim_pitch(int anim, float *pitch) {
    *pitch = 0.0f;
    switch (anim) {
        case HERO_ANIM_ICE_RUN:
            *pitch = -DEG(55);
            return 1;
        case HERO_ANIM_GRIND:
        case HERO_ANIM_GRIND_OTHER_SIDE:
        case HERO_ANIM_GRIND_POSE:
        case HERO_ANIM_GRIND_POSE + 1:
        case HERO_ANIM_GRIND_JUMP:
        case HERO_ANIM_WADE:
        case HERO_ANIM_ICE_STOP:
        case HERO_ANIM_IDLE_ICE:
            return 1;
        case HERO_ANIM_HIGH_JUMP:
        case HERO_ANIM_HIGH_JUMP + 1:
        case HERO_ANIM_HIGH_JUMP + 3:
            if (25.0f < g_hero.anim_frame)
                *pitch = -DEG(75);
            return 1;
    }
    return 0;
}
INCLUDE_ASM("asm/overlays", func_L00_0020DCB4);

/* The hero's heading back frames ago, 31 at most. */
float get_hero_yaw_history(int back) {
    Hero *hero = &g_hero;
    int frames = back < 32 ? back : 31;

    if (hero->yaw_ring_count < frames) {
        frames = hero->yaw_ring_count;
    }
    return hero->yaw_history[(hero->yaw_history_index - frames + 31) % 32];
}
extern char gCameraLvl[];

/* Adapted from Lombyte's project (GPL-3.0) for PAL: overlays/shared/ui_help_0020c758.c, FUN_L00_0020d6b0. */
/* How good a target is for the hero, who aims along yaw. Lower is better: the distance, times 1 plus the angle to the
   side in radians, and 7 more for a crate so that enemies come first. While the player looks around, the angle up or
   down counts too. *out_of_reach is 1 when the target is further
   than range, or outside max_yaw or max_pitch (0 or less for no limit). */
float score_hero_target_candidate(void *target_, float yaw, float range, float max_yaw, float max_pitch,
                                  int *out_of_reach) {
    Moby *target = target_;
    float from[4] __attribute__((aligned(16)));
    Hero *hero;
    char *pos = (char *)&g_hero + 128; /* KEPT: Hero.motion.pos; the hero goes from it below */
    float distance, yaw_off, off, pitch_off, widest, score;

    *out_of_reach = 0;
    qcopy(from, pos);
    hero = (Hero *)(pos - 128);
    /* The slam comes down: the ground under the hero counts, not how high they are. */
    if (hero->state.current == HERO_STATE_WRENCH_SLAM) {
        from[2] = hero->ground_z.f;
    }
    distance = fast_vec_dist(from, &target->pos);
    if (range < distance)
        *out_of_reach = 1;
    yaw_off = FastDiffRots(fast_atan2(target->pos.x - from[0], target->pos.y - from[1]), yaw);
    off = yaw_off;
    widest = yaw_off;
    pitch_off = FastDiffRots(fast_atan2(vec_distance_xy(from, &target->pos), target->pos.z - from[2]), 0.0f);
    /* In first person the aim goes from the camera. */
    if (hero->state.current == HERO_STATE_LOOK || hero->state.current == HERO_STATE_LOOK_WITH_WEAPON) {
        CameraSystem *camera = (CameraSystem *)gCameraLvl;
        float camera_yaw_off = FastDiffRots(
            fast_atan2(target->pos.x - camera->pos.f[0], target->pos.y - camera->pos.f[1]), camera->rot.f[2]);
        pitch_off =
            FastDiffRots(fast_atan2(vec_distance_xy(&camera->pos, &target->pos), target->pos.z - camera->pos.f[2]),
                         -camera->rot.f[1]);
        widest = pitch_off;
        off = camera_yaw_off + pitch_off;
        if (pitch_off < camera_yaw_off)
            widest = camera_yaw_off;
    }
    if (0.0f < max_yaw && max_yaw < widest)
        *out_of_reach = 1;
    if (0.0f < max_pitch && max_pitch < pitch_off)
        *out_of_reach = 1;
    score = distance + off * distance;
    if (is_crate_moby(target))
        score += 7.0f;
    return score;
}

extern void *active_mobies[];

/* The best target for the hero, who aims along yaw: of the mobys that are alive and can be aimed at, the one that
   score_hero_target_candidate likes most. 0 when none is in reach.
   Adapted from Lombyte's project (GPL-3.0) for PAL: overlays/shared/ui_help_0020c758.c, FUN_L00_0020d8f8. */
char *find_best_hero_heading_target(float range, float yaw, float max_yaw, float max_pitch) {
    char *best = 0;
    float best_score = 1.0e8f;
    int i = 0;
    Moby *moby;
    while ((moby = (Moby *)active_mobies[i]) != 0) {
        MobyTargetInfo *info = (MobyTargetInfo *)get_moby_target_info_lvl(moby);
        if (info != 0 && info->health != 0.0f && (moby->flags & MOBY_IS_TARGET)) {
            int out_of_reach;
            float score = score_hero_target_candidate(moby, yaw, range, max_yaw, max_pitch, &out_of_reach);
            if (out_of_reach == 0 && score < best_score) {
                best_score = score;
                best = (char *)moby;
            }
        }
        i++;
    }
    return best;
}

/* ---- Animations over the hero's own one ---- */

/* The animations that update_hero_condition_animation plays over the hero's own one. Our names, from when it does. */
enum HeroConditionAnim {
    CONDITION_ANIM_HEAVY_ITEM = 117,
    CONDITION_ANIM_SHOOTS = 118, /* a gun in use */
    CONDITION_ANIM_2 = 119, /* some targets ask for it */
    CONDITION_ANIM_SHORT_OF_AIR = 120,
    CONDITION_ANIM_LOOKS = 121, /* looks at a target */
    CONDITION_ANIM_NEARLY_DEAD = 123
};

/* The joints it moves: a row of the class's joint lists. */
#define CONDITION_ANIM_JOINTS 24

/* Values of Hero.condition_anim and MobyTargetInfo.look_anim. */
enum HeroCondition { CONDITION_LOOKS = 1, CONDITION_2 = 2, CONDITION_HEAVY_ITEM = 3 };

/* The animation for a HeroCondition, 0 for none. */
int select_hero_condition_animation_id(int condition) {
    switch (condition) {
        case CONDITION_LOOKS:
            return CONDITION_ANIM_LOOKS;
        case CONDITION_2:
            return CONDITION_ANIM_2;
        case CONDITION_HEAVY_ITEM:
            return CONDITION_ANIM_HEAVY_ITEM;
    }
    return 0;
}
/* The end of select_hero_condition_animation_id for CONDITION_2: retail jumps into it. */
int HeroAnimLookup_Part2(void) {
    return CONDITION_ANIM_2;
}
/* As HeroAnimLookup_Part2, for CONDITION_HEAVY_ITEM. */
int HeroAnimLookup_Part3(void) {
    return CONDITION_ANIM_HEAVY_ITEM;
}
extern unsigned char gHaveHeliPack[] NOT_SDA;
extern float frame_scale MACRO_ADDR;
extern int select_hero_condition_animation_id(int);

/* Plays one animation over the hero's own one, by what goes on. The last that is true counts: looks at a target, bends
   under a heavy item, has one health left, is short of air, shoots. It fades in and out, and weight says how much of it
   shows. */
void update_hero_condition_animation(void) {
    struct Hero *p = &g_hero;
    MobyAnimSlot *slot;
    int plays = 0;
    int anim = 0;
    float weight = 1.0f;
    float air;
    int item;
    if (p->look_target != 0) {
        MobyTargetInfo *target;
        plays = 1;
        target = (MobyTargetInfo *)get_moby_target_info_lvl(p->look_target);
        anim = CONDITION_ANIM_LOOKS;
        if (target != 0) {
            if (target->look_anim != 0) {
                anim = select_hero_condition_animation_id(target->look_anim);
                if (p->state.control_mode == HERO_MODE_RUN) {
                    weight = 0.7f;
                }
            }
        }
    }
    {
        struct Hero *q = &g_hero;
        if (q->condition_anim_timer != 0) {
            anim = select_hero_condition_animation_id(q->condition_anim);
            plays = 1;
        }
        if (q->health.hp == 1) {
            int own_anim = q->moby->next_seq;
            plays = 1;
            /* The hurt way to stand shows it already (what 90 and 130 are is not known). */
            if (own_anim == HERO_ANIM_IDLE_HURT || own_anim == 130 || own_anim == 90) {
                struct Hero *b = &g_hero;
                if (b->anim_changing == 0) {
                    plays = 0;
                }
            }
            weight = 0.8f;
            anim = CONDITION_ANIM_NEARLY_DEAD;
        }
    }
    {
        struct Hero *r = &g_hero;
        if (r->state.control_mode == HERO_MODE_SWIM && gHaveHeliPack[ITEM_O2_MASK - ITEM_HELI_PACK] == 0) {
            plays = 1;
            anim = CONDITION_ANIM_SHORT_OF_AIR;
            /* A quarter of it shows with full lungs, and all of it from a quarter of the air on. */
            air = IntToFloat(r->underwater_air) / IntToFloat(10000);
            air = 1.0f - air;
            weight = air + 0.25f;
            if (1.0f < weight) {
                weight = 1.0f;
            }
        }
    }
    item = hero_slot_item_id(0);
    if ((item >= ITEM_BLASTER && item <= ITEM_PYROCITOR) || item == ITEM_TESLA_CLAW) {
        struct Hero *s = &g_hero;
        if (s->item_anim_active != 0) {
            weight = 0.8f;
            plays = 1;
            anim = CONDITION_ANIM_SHOOTS;
        }
    }
    {
        struct Hero *w = &g_hero;
        if (plays) {
            if (w->condition_anim_slot == 0) {
                MobyAnimSlot *made =
                    (MobyAnimSlot *)allocate_moby_animation_slot(*(char **)&w->moby, CONDITION_ANIM_JOINTS);
                w->condition_anim_slot = made;
                *(s32 *)&made->weight = 0;
            }
        } else {
            if (w->condition_anim_slot == 0) {
                return;
            }
            if (ApproachValue(&w->condition_anim_slot->weight, 0.0f, frame_scale * 0.05f) == 0.0f) {
                release_moby_animation_slot(*(void **)&w->moby, &w->condition_anim_slot);
            }
        }
    }
    {
        struct Hero *z = &g_hero;
        slot = z->condition_anim_slot;
        if (slot != 0 && plays) {
            MobyAnimSlot *playing;
            ApproachValue(&slot->weight, weight, frame_scale * 0.05f);
            playing = z->condition_anim_slot;
            if (playing->next_seq != anim) {
                initialize_moby_animation_blend(z->moby, z->condition_anim_slot, anim, 0, scale_ticks(8), 1);
            } else {
                MobyAnim_StepBlend(z->moby, (unsigned char *)playing);
            }
        }
    }
}
extern short l00_hero_item_animation_slot_ids;
extern float g_frame_scale_sq MACRO_ADDR;
extern unsigned char g_class_slot[];
extern char *moby_class_headers[];
extern struct HeroEase hero_joint_eases[];
extern char hero_item_blend_pose_buffers[];

#define HAND_SLOT(i) (((Hero *)VIA_BASE(g_hero))->hand_anim_slot[i])

/* Which joints hand i moves: a row of the class's joint lists.
   KEPT: declared as a short, for the gp-relative address. */
#define HAND_JOINTS(i) (((int *)&l00_hero_item_animation_slot_ids)[i])

/* The poses of the sequences below this one are packed, and need a buffer to unpack to (assumed). */
#define FIRST_UNPACKED_HAND_ANIM 23
#define HAND_POSE_BUFFER(hand, which) (hero_item_blend_pose_buffers + ((hand) * 2048 + (which) * 1024))

/* Hero.hand_anim_slot is for holding an item, held_item_anim_blend for using it, over that. */

/* Holds the item in slot 0: an animation of the arm for each hand that the item needs, in step with the hero's own one.
   In the animations of hero_get_state_aim_pitch the arm holds the item as when the hero stands still. */
void update_hero_item_slot_blends(void) {
    int i;

    for (i = 0; i < 2; i++) {
        Hero *g = (Hero *)VIA_BASE(g_hero);
        MobyAnimSlot *arm;

        int changes; /* the hero goes to another animation */
        struct {
            short v;
        } arm_changes;
        int own_pitch;
        int k;
        int j;
        float pitch;
        MobyAnimSlot *old = HAND_SLOT(i);

        /* Makes the animation when the item needs this hand, and lets it fade out when not. */
        if (old != 0 && old->releasing != 0) {
            if (ApproachValue(&old->weight, 0.0f, frame_scale * 0.1f) == 0.0f) {
                release_moby_animation_slot(g->moby, (void **)&HAND_SLOT(i));
            }
        } else {
            int hands = g->item_hands;
            int needed = 0;

            if (hands != 0 && (i == 0 || hands == 2)) {
                needed = 1;
            }
            {
                Hero *h = (Hero *)VIA_BASE(g_hero);
                if (h->hide_item != 0) {
                    MobyAnimSlot *held;
                    needed = 0;
                    held = HAND_SLOT(i);
                    if (held != 0) {
                        held->releasing = 1;
                    }
                }
            }
            if (needed) {
                Hero *h = (Hero *)VIA_BASE(g_hero);
                if (HAND_SLOT(i) == 0) {
                    MobyAnimSlot *made = (MobyAnimSlot *)allocate_moby_animation_slot(h->moby, HAND_JOINTS(i));
                    HAND_SLOT(i) = made;
                    made->weight = 0.0f;
                    /* Classes 1 and 2 have the animations of the two arms (assumed). */
                    HAND_SLOT(i)->class_header = moby_class_headers[g_class_slot[i + 1]];
                }
            } else {
                Hero *h = (Hero *)VIA_BASE(g_hero);
                MobyAnimSlot *unused = HAND_SLOT(i);
                if (unused == 0) {
                    continue;
                }
                if (ApproachValue(&unused->weight, 0.0f, frame_scale * 0.1f) == 0.0f) {
                    release_moby_animation_slot(h->moby, (void **)&HAND_SLOT(i));
                }
            }
        }

        {
            Hero *h = (Hero *)VIA_BASE(g_hero);
            Moby *hero_moby;
            arm = HAND_SLOT(i);
            if (arm == 0) {
                continue;
            }
            hero_moby = h->moby;
            /* Makes room for the animation of using the item, and comes back after it. */
            changes = hero_moby->seq != hero_moby->next_seq;
            if (h->held_item_anim_blend[0] != 0 && h->item_anim_fade == 0) {
                ApproachValue(&arm->weight, 0.0f, frame_scale * 0.1f);
            } else if (arm->releasing == 0) {
                ApproachValue(&arm->weight, 1.0f, frame_scale * 0.1f);
            }
        }

        arm_changes.v = 0;
        if (changes) {
            Hero *h = (Hero *)VIA_BASE(g_hero);
            if (h->anim_changing != 0) {
                int arm_anim = return_hero_animation_id_unchanged(arm->next_seq);
                if (arm_anim != return_hero_animation_id_unchanged(h->moby->next_seq)) {
                    arm_changes.v = arm->seq != arm->next_seq;
                }
            }
        }
        arm->seq_changed = arm_changes.v;

        /* The hero's own animation is wrong for the arm: goes to the one for standing still, and back after it. */
        own_pitch = hero_get_state_aim_pitch(g->moby->next_seq, &pitch);
        if (own_pitch != 0 || arm->blending != 0) {
            if (pitch != 0.0f) {
                float scale = g_frame_scale_sq;
                struct HeroEase *eases = hero_joint_eases;
                eases[HERO_JOINT_ARM_2].rot_target.f[1] = pitch;
                eases[HERO_JOINT_ARM_1].rot_target.f[1] = pitch;
                eases[HERO_JOINT_ARM_2].accel = scale * 0.05f;
                eases[HERO_JOINT_ARM_2].max_speed = scale * 0.3f;
                eases[HERO_JOINT_ARM_1].accel = scale * 0.05f;
                eases[HERO_JOINT_ARM_1].max_speed = scale * 0.3f;
            }
            if (own_pitch != 0 && (arm->blending == 0 || arm->next_seq != 0)) {
                {
                    if (arm->seq == arm->next_seq || 0.5f < arm->blend) {
                        arm->seq = arm->next_seq;
                        arm->frame = arm->next_frame;
                    }
                    arm->blend = 0.0f;
                    arm->next_seq = 0;
                    arm->next_frame = 0;
                    arm->speed = 1.0f;
                    arm->blend_rate = 1.0f / (float)scale_ticks(15);
                    arm->blending = 1;
                    arm->blend_started = 0;
                }
            }
            if (own_pitch == 0) {
                if (arm->blend_started == 0) {
                    Moby *hero_moby = g->moby;
                    arm->next_seq = resolve_moby_animation_id(hero_moby, hero_moby->next_seq);
                    arm->next_frame = 0;
                    arm->blend_started = 1;
                    arm->blend = 0.0f;
                    arm->speed = 0.0f;
                } else {
                    float blend = arm->blend + frame_scale * 0.1f;
                    arm->blend = blend;
                    if (1.0f < blend) {
                        arm->blend = 1.0f;
                    }
                    if (arm->blend == 1.0f) {
                        arm->blending = 0;
                    }
                }
            } else {
                arm->speed = 1.0f;
            }
            for (j = 0; j < 2; j++) {
                unsigned char *id = &arm->seq;
                u8 *e = arm->has_pose;
                if (id[j] < FIRST_UNPACKED_HAND_ANIM) {
                    e[j] = 1;
                    arm->pose_buffers[j] = HAND_POSE_BUFFER(i, j);
                } else {
                    e[j] = 0;
                }
            }
            MobyAnim_StepBlend(g->moby, (unsigned char *)arm);
        } else {
            /* The same sequence, frame and blend as the whole hero. */
            if (arm->seq_changed == 0) {
                Hero *h = (Hero *)VIA_BASE(g_hero);
                for (k = 0; k < 2; k++) {
                    if (!changes || k == 1) {
                        Moby *hero_moby = h->moby;
                        unsigned char *p = &arm->seq;
                        p[k] = resolve_moby_animation_id(
                            (char *)hero_moby, ((Moby *)((char *)hero_moby + k))->seq /* KEPT: seq, then next_seq */);
                    }
                }
            }
            if (arm->seq_changed != 0) {
                float blend = arm->blend + frame_scale * 0.15f;
                arm->blend = blend;
                if (1.0f <= blend) {
                    arm->seq = arm->next_seq;
                    arm->frame = arm->next_frame;
                    arm->seq_changed = 0;
                }
            } else {
                if (!changes) {
                    arm->frame = g->moby->frame;
                }
                /* arm is never null: both branches are the same, and the compiler merges them; keeps retail's
                   registers. */
                if (arm) {
                    arm->next_frame = g->moby->next_frame;
                    arm->blend = g->moby->anim_time;
                } else {
                    arm->next_frame = g->moby->next_frame;
                    arm->blend = g->moby->anim_time;
                }
            }
            for (j = 0; j < 2; j++) {
                unsigned char *id = &arm->seq;
                u8 *e = arm->has_pose;
                if (id[j] < FIRST_UNPACKED_HAND_ANIM) {
                    e[j] = 1;
                    arm->pose_buffers[j] = HAND_POSE_BUFFER(i, j);
                } else {
                    e[j] = 0;
                }
            }
            MobyAnim_StepBlend(g->moby, (unsigned char *)arm);
        }
    }
}
extern ItemDef item_defs[] __attribute__((section(".data")));
extern char hero_globals_base[];
extern short l00_hero_item_animation_slot_ids;

/* A hero who stood still while they used an item starts to move, so their own animation is a run now: starts the
   animation of using the item for each hand that has none yet. Both are control modes, before and now. Only for items
   whose animation goes on until the button is let go. */
void create_missing_hero_item_slot_animations(int old_mode, int new_mode) {
    struct Hero *g = &g_hero;
    int i;
    int anim;
    MobyAnimSlot *made;
    if (g->vehicle_mode != HERO_AS_RATCHET)
        return;
    if (g->item_anim_active == 0)
        return;
    if (g->item_anim_held == 0)
        return;
    if (old_mode != HERO_MODE_IDLE)
        return;
    if (new_mode == HERO_MODE_IDLE)
        return;
    i = hero_slot_item_id(0); /* the item; then a hand */
    anim = item_defs[i].move_anim;
    if (anim == -1)
        return;
    i = 0;
    while (i < 2) {
        Hero *k = &g_hero;
        if (k->held_item_anim_blend[i] == 0) {
            Hero *h;
            if (i == 1 && k->item_hands != 2)
                break;
            h = &g_hero;
            made = (MobyAnimSlot *)allocate_moby_animation_slot(h->moby, HAND_JOINTS(i));
            h->held_item_anim_blend[i] = made;
            if (made != 0) {
                h->item_anim_fade = 0;
                made->weight = 0.0f;
                initialize_moby_animation_blend(h->moby, made, anim, 0, scale_ticks(15), 1);
                made->speed = 1.0f;
            }
        }
        i++;
    }
}
extern s32 hero_slot_item_id(s32);


/* Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/ui_help_0020c758.c, FUN_L00_0020e4c8. */
/* The hero uses the item in slot 0: starts its animation. A hero who stands still uses the whole body for it, unless a
   wall is right in front of the item. Else it is only for the arms, over the hero's own animation. */
void start_equipped_item_animation(void) {
    s32 item, idle_anim, blend_frames, move_anim, i;
    MobyAnimSlot *made;
    Hero *hero;
    item = hero_slot_item_id(0);
    if (item == -1 || item == 0)
        return;
    hero = &g_hero;
    hero->item_anim_item_id = item;
    idle_anim = item_defs[item].idle_anim;
    move_anim = item_defs[item].move_anim;
    if (hero->state.control_mode == HERO_MODE_CROUCH)
        move_anim = item_defs[item].crouch_anim;
    hero->item_anim_active = 1;
    {
        s32 held = item_defs[item].anim_held;
        hero->item_anim_held = held;
    }
    blend_frames = scale_ticks(10);
    if (item_defs[item].hands == 0)
        blend_frames = scale_ticks(11);
    if (hero->state.control_mode == HERO_MODE_IDLE && hero->item_near_wall == 0) {
        hero->item_hold_anim = idle_anim;
        set_hero_animation(idle_anim, 0, blend_frames);
        return;
    }
    if (move_anim == -1)
        return;
    for (i = 0; i < 2 && (i != 1 || g_hero.item_hands == 2); i++) {
        if (g_hero.held_item_anim_blend[i] != 0) {
            release_moby_animation_slot(g_hero.moby, &g_hero.held_item_anim_blend[i]);
        }
        made = (MobyAnimSlot *)allocate_moby_animation_slot(g_hero.moby, HAND_JOINTS(i));
        g_hero.held_item_anim_blend[i] = made;
        if (made != 0) {
            g_hero.item_hold_anim = move_anim;
            g_hero.item_anim_fade = 0;
            made->weight = 1.0f;
            initialize_moby_animation_blend(g_hero.moby, made, g_hero.item_hold_anim, 0, blend_frames, 1);
        }
    }
}

/* Stops the animation of using an item: the arms fade out, or the hero goes back to the normal way to stand. */
void cancel_hero_item_animation(void) {
    struct Hero *g = &g_hero;
    if (g->item_anim_active != 0) {
        if (g->held_item_anim_blend[0] != 0) {
            g->item_anim_fade = 1;
        } else if (g->state.current == HERO_STATE_IDLE) {
            Moby *m = g->moby;
            if (m->next_seq == g->item_hold_anim) {
                int idle = hero_idle_sequence(0);
                set_hero_animation(idle, 0, -2.0f);
            }
        }
        g_hero.item_anim_active = 0;
        g_hero.item_anim_held = 0;
    }
}

/* Keeps the animations of using an item going, changes them when the hero starts or stops to crouch, and fades them
   out: one that is not held after its first round. A held one without ammo stops. Then it makes the axes that the
   item is aimed along (Hero.basis): on a rail toward the moby to look at, or along the rail; else those of the hero. */
void update_hero_held_items_and_orientation(void) {
    struct Hero *owner = &g_hero;
    int hand;

    if (owner->item_anim_active != 0 && owner->item_anim_held != 0) {
        if (get_ammo(-1) == 0) {
            cancel_hero_item_animation();
        }
    }

    for (hand = 0; hand < 2; hand++) {
        struct Hero *slot_owner = &g_hero;
        MobyAnimSlot **slot = slot_owner->held_item_anim_blend + hand;
        MobyAnimSlot **current;
        int item_id;
        int animation;

        if (*slot == 0) {
            continue;
        }
        item_id = hero_slot_item_id(0);
        if (item_id == slot_owner->item_anim_item_id) {
            animation = item_defs[item_id].move_anim;
            if (slot_owner->state.control_mode == HERO_MODE_CROUCH) {
                animation = item_defs[item_id].crouch_anim;
            }
            if (animation != -1 && (*slot)->next_seq != animation) {
                slot_owner->item_hold_anim = animation;
                initialize_moby_animation_blend(slot_owner->moby, *slot, slot_owner->item_hold_anim, 0, scale_ticks(8),
                                                1);
            }
        }

        current = slot_owner->held_item_anim_blend + hand;
        {
            struct Hero *pose_owner = &g_hero;
            MobyAnim_StepBlend(pose_owner->moby, (u8 *)*current);

            if (pose_owner->item_anim_fade != 0) {
                if (pose_owner->item_anim_fade == 2) {
                    ApproachValue(&(*current)->weight, 0.0f, frame_scale * 0.25f);
                } else {
                    ApproachValue(&(*current)->weight, 0.0f, frame_scale * 0.07f);
                }
                owner = &g_hero;
                if ((*slot)->weight != 0.0f) {
                    continue;
                }
                release_moby_animation_slot(owner->moby, (void **)slot);
                return; /* the other hand and the axes wait for the next frame */
            } else {
                ApproachValue(&(*current)->weight, 1.0f, frame_scale * 0.2f);
                if (((*current)->events & MOBY_ANIM_LOOPED) == 0) {
                    continue;
                }
                if (pose_owner->item_anim_held == 0) {
                    pose_owner->item_anim_fade = 1;
                    (*current)->speed = 0.0f;
                    pose_owner->item_anim_active = 0;
                    return;
                }
            }
        }
    }

    {
        struct Hero *pose_owner = &g_hero;
        if (pose_owner->state.control_mode == HERO_MODE_GRIND) {
            Moby *target = pose_owner->grind_look_moby;

            if (target != 0) {
                pose_owner->held_pose_rot.q = pose_owner->motion.rot.q;
                pose_owner->held_pose_rot.f[2] = fast_atan2(target->pos.x - pose_owner->motion.pos.f[0],
                                                            target->pos.y - pose_owner->motion.pos.f[1]);
                pose_owner->held_pose_rot.f[1] = -pose_owner->rail_pitch;
            } else {
                pose_owner->held_pose_rot.q = pose_owner->motion.rot.q;
                pose_owner->held_pose_rot.f[2] = FastAddRots(pose_owner->rail_dir_yaw, pose_owner->rail_lean);
                pose_owner->held_pose_rot.f[1] = -pose_owner->rail_pitch;
            }
            /* KEPT: Hero.basis, held_pose_rot 64 bytes after it and facing_x 48. */
            {
                char *basis = hero_basis;
                euler_rotation_basis(basis, basis + 64);
                clear_u64_value(basis + 48);
                ((float *)basis)[12] = 1.0f;
                transform_vector_by_basis(basis + 48, basis + 48, basis);
            }
        } else {
            Moby *moby = pose_owner->moby;
            VecQuad *basis = (VecQuad *)pose_owner->basis;
            float *offset = &pose_owner->facing_x;
            basis[0] = *(VecQuad *)&moby->rot_row0;
            basis[1] = *(VecQuad *)&moby->rot_row1;
            basis[2] = *(VecQuad *)&moby->rot_row2;
            clear_u64_value(offset);
            pose_owner->facing_x = 1.0f;
            transform_vector_by_basis(offset, offset, basis);
            pose_owner->held_pose_rot.q = pose_owner->motion.rot.q;
        }
    }
}
#include "structs/moby.h"

/* ---- The mobys of the items ---- */

extern char pad_globals_base[];
extern char help_stats_base[] NOT_SDA;
extern int rendered_frame_count MACRO_ADDR;
extern int g_game_language[] MACRO_ADDR; /* [1] is quick_swap_item (hero_switch_item) */
extern int wrench_in_hand MACRO_ADDR;
extern int thruster_pack_chosen MACRO_ADDR;
extern unsigned char gHaveMapOMatic[] NOT_SDA;

#define HERO ((struct Hero *)VIA_BASE(g_hero))

/* What the player chose last for slot i. It is saved, and stays when the hero has to take the
   O2 Mask or the Hydro-Pack. Boots that the place asks for do replace it. */
#define CHOSEN_ITEM(i) (((int *)VIA_BASE(chosen_items))[i])
/* CHOSEN_ITEM(1). KEPT: retail adds the base and the 4 one after the other here. */
#define CHOSEN_BOOTS (((struct { int a[6]; } *)VIA_BASE(chosen_items))->a[1])

/* Whether the player has one of the items that are always on: ITEM_MAP_O_MATIC to ITEM_PERSUADER. */
#define HAVE_ALWAYS_ON(item) (gHaveMapOMatic[(item) - ITEM_MAP_O_MATIC] != 0)

/* A new item is drawn as far as 32 away. Moby.spawn_frame of a living moby is the light on it (assumed), so it gets
   that of the hero. */
#define SHOW_WITH_HERO(m) \
    (m)->draw_dist = 32;  \
    (m)->visible = 1;     \
    (m)->spawn_frame = HERO->moby->spawn_frame;

/* What CreateMoby does not do for some classes; what it is for is not known. */
#define SET_METAL_DIST(m)                   \
    if ((m)->pclass->metal_part_count != 0) \
        (m)->metal_dist = 24;

/* Spawns the mobys of the hero's items that are not there yet. First what a switch asked for (selected_item, not for
   the feet), else the Wrench if it was in the hand, else what the player chose last, else a default: the Wrench, or
   the Heli-Pack or Thruster-Pack on the back. The item in the hand waits a few frames after the old one
   (respawn_frame), and for a switch that is still to come. */
void spawn_hero_item_mobies(void) {
    struct Moby *m;
    int id;
    int slot;
    struct Hero *at_slot;
    int i;
    struct Moby *head;
    struct Moby *map;
    struct Moby *grabber;
    struct Moby *persuader;
    int pack;
    int chosen;

    /* The hand. The Wrench goes with Square, everything else with Circle. */
    if (HERO->items[0].moby == 0 && rendered_frame_count > HERO->items[0].respawn_frame &&
        (HERO->pending_item[0] == 0 || HERO->pending_item[0] == ITEM_DEVASTATOR_36)) {
        id = HERO->selected_item[0];
        if (id == 0) {
            if (wrench_in_hand != 0 || (chosen = CHOSEN_ITEM(0)) == 0)
                id = ITEM_WRENCH;
            else
                id = chosen;
        }
        /* Unpacks the class when the level does not have it, and lets the joints of the last item go. */
        select_world_object_resource_tables(item_defs[id].oclass, -1);
        for (i = 0; i < 3; i++) {
            FastMemSet(&HERO->item_eases[i], 0, sizeof(struct HeroEase));
            HERO->item_eases[i].attach_joint = -1;
        }
        HERO->items[0].item_id = id;
        slot = item_defs[id].slot;
        at_slot = HERO_AT_SLOT(HERO, slot);
        m = CreateMoby(item_defs[at_slot->items[0].item_id].oclass);
        if (m != 0) {
            SHOW_WITH_HERO(m)
            SET_METAL_DIST(m)
            at_slot->items[0].moby = m;
            at_slot->items[0].state = HERO_ITEM_READY;
            if (id == ITEM_WRENCH) {
                at_slot->items[0].button_mask = PAD_SQUARE;
                MobyBlendAnimation(m, 1, 0, 1);
            } else {
                at_slot->items[0].button_mask = PAD_CIRCLE;
            }
            HERO->item_hands = item_defs[(HERO_AT_SLOT(HERO, slot))->items[0].item_id].hands;
        }
    }

    /* The back: the pack, hidden while Clank is not there (pack_disabled). */
    if (HERO->items[3].moby == 0) {
        pack = HERO->selected_item[3];
        if (pack == 0) {
            pack = CHOSEN_ITEM(3);
            if (pack == 0)
                pack = thruster_pack_chosen != 0 ? ITEM_THRUSTER_PACK : ITEM_HELI_PACK;
        }
        HERO->items[3].item_id = pack;
        m = CreateMoby(item_defs[pack].oclass);
        if (m != 0) {
            SHOW_WITH_HERO(m)
            SET_METAL_DIST(m)
            HERO->items[3].state = HERO_ITEM_READY;
            HERO->items[3].moby = m;
            if (HERO->pack_disabled != 0)
                m->flags |= MOBY_HIDDEN | MOBY_NO_ANIM;
            if (HERO->pack_disabled == 0 && HERO->items[3].item_id == ITEM_THRUSTER_PACK) {
                spawn_thruster_pack_flame(0);
                spawn_thruster_pack_flame(1);
            }
        }
    }

    /* The plain pack under it, which stays when the other one changes. */
    if (HERO->items[3].moby2 == 0) {
        m = CreateMoby(item_defs[ITEM_PLAIN_PACK].oclass);
        if (m != 0) {
            SHOW_WITH_HERO(m)
            SET_METAL_DIST(m)
            HERO->items[3].state = HERO_ITEM_READY;
            HERO->items[3].moby2 = m;
            if (HERO->pack_disabled != 0)
                m->flags |= MOBY_HIDDEN | MOBY_NO_ANIM;
        }
    }

    /* The head: nothing by default. */
    if (HERO->items[2].moby == 0 && (CHOSEN_ITEM(2) != 0 || HERO->selected_item[2] != 0)) {
        if (HERO->selected_item[2] != 0)
            HERO->items[2].item_id = HERO->selected_item[2];
        else
            HERO->items[2].item_id = CHOSEN_ITEM(2);
        head = CreateMoby(item_defs[HERO->items[2].item_id].oclass);
        if (head != 0) {
            SHOW_WITH_HERO(head)
            head->flags |= MOBY_NO_UPDATE;
            head->update = 0;
            SET_METAL_DIST(head)
            head->flags |= 0x800;
            HERO->items[2].moby = head;
            HERO->items[2].state = HERO_ITEM_READY;
        }
    }

    /* The feet: two boots. */
    if (HERO->items[1].moby == 0 && CHOSEN_BOOTS != 0) {
        HERO->items[1].item_id = CHOSEN_BOOTS;
        m = CreateMoby(item_defs[CHOSEN_BOOTS].oclass);
        if (m != 0) {
            SHOW_WITH_HERO(m)
            SET_METAL_DIST(m)
            HERO->items[1].moby = m;
            HERO->items[1].state = HERO_ITEM_READY;
        }
        m = CreateMoby(item_defs[CHOSEN_BOOTS].oclass2);
        if (m != 0) {
            SHOW_WITH_HERO(m)
            SET_METAL_DIST(m)
            HERO->items[1].moby2 = m;
            HERO->items[1].state = HERO_ITEM_READY;
        }
    }

    /* What is always on, as soon as the player has it. The Bolt Grabber shares the slot, and its item_id goes over
       that of the Map-O-Matic. */
    if (HERO->items[4].moby == 0 && HAVE_ALWAYS_ON(ITEM_MAP_O_MATIC)) {
        map = CreateMoby(item_defs[ITEM_MAP_O_MATIC].oclass);
        HERO->items[4].item_id = ITEM_MAP_O_MATIC;
        if (map != 0) {
            SHOW_WITH_HERO(map)
            SET_METAL_DIST(map)
            HERO->items[4].moby = map;
            HERO->items[4].state = HERO_ITEM_READY;
        }
    }

    if (HERO->items[4].moby2 == 0 && HAVE_ALWAYS_ON(ITEM_BOLT_GRABBER)) {
        grabber = CreateMoby(item_defs[ITEM_BOLT_GRABBER].oclass);
        HERO->items[4].item_id = ITEM_BOLT_GRABBER;
        if (grabber != 0) {
            SHOW_WITH_HERO(grabber)
            HERO->items[4].moby2 = grabber;
            HERO->items[4].state = HERO_ITEM_READY;
        }
    }

    if (HERO->items[5].moby == 0 && HAVE_ALWAYS_ON(ITEM_PERSUADER)) {
        persuader = CreateMoby(item_defs[ITEM_PERSUADER].oclass);
        HERO->items[5].item_id = ITEM_PERSUADER;
        if (persuader != 0) {
            SHOW_WITH_HERO(persuader)
            HERO->items[5].moby = persuader;
            HERO->items[5].state = HERO_ITEM_READY;
        }
    }
}
#undef HERO

/* How different two rotations are: the sum of the differences of their nine numbers. */
float rotation_difference(float *a, float *b) {
    float s = 0.0f;
    int i, j;
    for (i = 0; i < 3; i++) {
        float *q = (float *)((i << 4) + (int)b);
        float *p = (float *)((i << 4) + (int)a);
        for (j = 0; j < 3; j++) {
            s += absolute_float(*p++ - *q++);
        }
    }
    return s;
}
extern int hero_item_history_delay_target SDATA(hero_item_history_delay_target);

extern float rotation_difference(float *a, float *b);

#define ITEM_HISTORY_ROWS 16

/* The row of Hero.item_history from age + 15 frames ago, so -15 is the newest: item_history_index is the next one to
   write. KEPT: age starts at -15 instead of 0, in a variable. */
#define ITEM_HISTORY_ROW(hero, age) (((hero)->item_history_index - (age)) % ITEM_HISTORY_ROWS)

/* Steadies the item in the hand, which would shake with the hero's arms: keeps its last 16 rotations, matrix being the
   new one, and gives it the average of the newest few. One or two that differ a lot from the others do not count.
   BUG: difference is never cleared, so its sums start with what was left on the stack. */
void update_hero_item_rotation_from_history(Moby *item, void *matrix) {
    Vec4 average[4];
    float difference[ITEM_HISTORY_ROWS]; /* of each row to all the others */
    int row;
    int odd_ones;
    float *differences;
    char *item_rot;
    int frames, i, k, used;
    float most;

    /* Stores the new rotation. */
    {
        Hero *hero = &g_hero;
        copy_matrix3x4(g_hero.item_history[hero->item_history_index], matrix);
        normalize_vector_triplet(g_hero.item_history[hero->item_history_index]);

        hero->item_history_index = (hero->item_history_index + 1) % ITEM_HISTORY_ROWS;
        hero->item_history_count = hero->item_history_count + 1;
        if (hero->item_history_count > ITEM_HISTORY_ROWS) {
            hero->item_history_count = ITEM_HISTORY_ROWS;
        }
    }

    for (k = 0; k < 3; k++) {
        clear_u64_value(&average[k]);
    }

    {
        struct Hero *hero = &g_hero;
        /* How many frames to look back; it changes by one a frame. Running shakes the hand least (assumed). */
        if (hero->state.control_mode == HERO_MODE_HOVERBOARD) {
            hero_item_history_delay_target = 14;
        } else if (hero->state.current == HERO_STATE_RUN) {
            hero_item_history_delay_target = 5;
        } else {
            hero_item_history_delay_target = 11;
        }
    }

    {
        Hero *hero = &g_hero;
        if (hero->item_history_delay < hero_item_history_delay_target) {
            hero->item_history_delay = hero->item_history_delay + 1;
        } else if (hero_item_history_delay_target < hero->item_history_delay) {
            hero->item_history_delay = hero->item_history_delay - 1;
        }
    }

    {
        Hero *hero = &g_hero;
        frames = hero->item_history_delay;
        if (frames < 2) {
            frames = 2;
        }
        if (hero->item_history_count < frames) {
            return;
        }
    }

    item_rot = (char *)&item->rot;
    odd_ones = 0;

    for (i = 0; i < frames; i++) {
        Hero *hero = &g_hero;
        int age;
        differences = difference;
        age = i - 15;
        row = ITEM_HISTORY_ROW(hero, age);
        for (k = 0; k < frames; k++) {
            if (i != k) {
                Hero *hero = &g_hero;
                int other_age = k - 15;
                int other = ITEM_HISTORY_ROW(hero, other_age);
                *(float *)((char *)differences - (-(i * 4))) += /* KEPT: differences[i], added the other way round */
                    rotation_difference(g_hero.item_history[row][0], g_hero.item_history[other][0]);
            }
        }
    }

    most = 0.0f;
    for (i = 0; i < frames; i++) {
        if (most < difference[i]) {
            most = difference[i];
        }
    }

    /* The odd ones: they differ more than a fifth of what the oddest does. */
    for (i = 0; i < frames; i++) {
        if (most * 0.2f < difference[i]) {
            odd_ones++;
        }
    }

    used = 0;
    for (i = 0; i < frames; i++) {
        if (most * 0.2f < difference[i] && odd_ones > 0 && odd_ones < 3) {
            continue;
        }
        used++;
        {
            Hero *hero = &g_hero;
            int age = i - 15;
            row = ITEM_HISTORY_ROW(hero, age);
            for (k = 0; k < 3; k++) {
                FastVecAdd(&average[k], &average[k], g_hero.item_history[row][k]);
            }
        }
    }

    for (k = 0; k < 3; k++) {
        FastVecScale(&average[k], &average[k], 1.0f / (float)used);
    }
    matrix_to_euler(average, item_rot);
}
extern struct HeroEase hero_joint_eases[];
extern int level_game_mode MACRO_ADDR;
extern short steady_held_items MACRO_ADDR;
/* 1 in the data, and nothing sets it: whether items for one or two hands are kept steady. */
#define STEADY_HELD_ITEMS (*(int *)&steady_held_items)

extern s32 level_frame_counter MACRO_ADDR;
extern unsigned char gCheats[] MACRO_ADDR;
extern u8 l00_hero_item_10_17_20_25_joint_selection[];
extern u8 l00_hero_item_10_17_20_25_packed_pose[];
extern u8 source_bone4_joints_class1b1[];
extern u8 source_bone4_pose_buffer[];
extern u8 source_bone4_joints_default[];
extern u8 l00_hero_item_28_29_primary_joint_selection[];
extern u8 l00_hero_item_28_29_primary_packed_pose[];
extern u8 l00_hero_item_28_29_secondary_joint_selection[];
extern u8 l00_hero_item_28_29_secondary_packed_pose[];
extern u8 l00_hero_item_pair_scale_state[];

extern s32 truncate_float_to_s32(f32);

/* The hero's joints that carry items (ItemDef.joint), as 4x4 matrices from Hero + 0xAC0 on: axes in the first three
   rows, place in the last. */
#define JOINT_MATRIX(joint) ((u8 *)VIA_BASE(hero_joint_world_matrices) + (joint) * 64)
#define JOINT_POS(joint) ((char *)&g_hero + 2800 + (joint) * 64)
/* The other boot; ItemDef.joint is for the first. */
#define JOINT_SECOND_BOOT 3

/* Where the item would be in the hand, while it flies about: where the wrench comes back to. 32 bytes before
   Hero.items[i]. */
#define SLOT_HAND_POS(slot_offset) ((char *)&g_hero + 4208 + (slot_offset))
#define SLOT_HAND_ROT(slot_offset) ((char *)&g_hero + 4224 + (slot_offset))

#define PACK_GLOW_CLASS 1204 /* no name in the enum */

/* Puts the mobys of the hero's items on the joints that hold them. A thrown item keeps its own place. What the hero
   wears (gloves, headgear, boots) gets a pose from the hero's own joints. Items for one or two hands go through
   update_hero_item_rotation_from_history, and the rest sit on their joint just as it is. In a cutscene only the things
   that are always on. At the end the glow of the pack goes from dark to bright and back every 120 ticks. */
void update_hero_item_mobys(void) {
    union {
        f32 direction[4];
        VecQuad saved[2];
    } scratch __attribute__((aligned(16)));
    f32 glow_matrix[4][4] __attribute__((aligned(16)));
    s32 i;
    s32 j;
    s32 joint;
    s32 glove;
    s32 headgear;
    s32 boots;
    s32 random_range;
    s32 item_id;
    u8 *slot_vec;
    u8 *joint_mtx;
    s32 color_red;
    s32 red;
    s32 color_green;
    s32 color_blue;
    Moby *moby;
    s32 slot_offset;
    Hero *slot;
    Moby *effect;
    Moby *created;
    f32 wave;
    for (i = 0; i < 7; i++) {
        if (((level_game_mode == GAME_MODE_CUTSCENE) || (level_game_mode == GAME_MODE_SPACE)) && (i != 4) && (i != 5))
            continue;
        slot_offset = i * sizeof(HeroItemSlot);
        joint_mtx = (u8 *)VIA_BASE(hero_joint_world_matrices);
        for (j = 0; j < 2; j++) {
            /* Second mobys: the other boot, the plain pack, the Bolt Grabber. */
            if ((j > 0) && (i != 1) && (i != 3) && (i != 4))
                break;
            slot = (Hero *)((char *)&g_hero + slot_offset);
            moby = slot->items[0].moby;
            if (j == 1)
                moby = slot->items[0].moby2;
            if (moby != 0) {
                moby->spawn_frame = g_hero.moby->spawn_frame;
                item_id = slot->items[0].item_id;
                joint = item_defs[item_id].joint;
                if ((i == 1) && (j == 1))
                    joint = JOINT_SECOND_BOOT;
                if (slot->items[0].thrown != 0) {
                    slot_vec = SLOT_HAND_POS(slot_offset);
                    qcopy(slot_vec, JOINT_POS(joint));
                    slot_vec = SLOT_HAND_ROT(slot_offset);
                    matrix_to_euler(JOINT_MATRIX(joint), slot_vec);
                    MobyAnimAdvance(moby);
                    moby_build_matrix(moby);
                    moby->flags &= ~MOBY_NO_BOUNDS;
                } else {
                    qcopy(&moby->pos, JOINT_POS(joint));
                    if ((STEADY_HELD_ITEMS == 0) || (item_defs[item_id].hands == 0)) {
                        glove = is_glove_in_slot(i);
                        headgear = is_headgear_in_slot(i);
                        boots = are_boots_in_slot(i);
                        if (((glove == 0) && (headgear == 0)) && (boots == 0))
                            MobyAnimAdvance(moby);
                        moby_build_matrix(moby);
                        copy_matrix3x4(&moby->rot_row0, JOINT_MATRIX(joint));
                        if (((glove == 0) && (headgear == 0)) && (boots == 0))
                            normalize_vector_triplet(&moby->rot_row0);
                        scratch.direction[0] = 1.0f;
                        scratch.direction[1] = 0.0f;
                        scratch.direction[2] = 0.0f;
                        transform_vector_by_basis(scratch.direction, scratch.direction, &moby->rot_row0);
                        moby->rot.y = -fast_atan2(vector_length_xy(scratch.direction), scratch.direction[2]);
                        moby->rot.z = fast_atan2(scratch.direction[0], scratch.direction[1]);
                        refresh_moby_spatial_bounds_from_basis(moby);
                        moby->flags |= MOBY_NO_UPDATE | MOBY_NO_BOUNDS;
                        if (glove != 0) {
                            pack_pose(l00_hero_item_10_17_20_25_joint_selection, l00_hero_item_10_17_20_25_packed_pose,
                                      moby->pclass, 0, 0);
                            *(s32 *)&moby->anim_time = 0;
                            *(s32 *)&moby->frame = 0; /* and next_frame, seq, next_seq */
                            moby->cur_frame_data = l00_hero_item_10_17_20_25_packed_pose;
                            moby->next_frame_data = l00_hero_item_10_17_20_25_packed_pose;
                        } else if (headgear != 0) {
                            if (moby->oclass == MOBY_CLASS_SONIC_SUMMONER)
                                pack_pose(source_bone4_joints_class1b1, source_bone4_pose_buffer, moby->pclass, 6, 0);
                            else
                                pack_pose(source_bone4_joints_default, source_bone4_pose_buffer, moby->pclass, 0, 0);
                            *(s32 *)&moby->anim_time = 0;
                            moby->cur_frame_data = source_bone4_pose_buffer;
                            moby->next_frame_data = source_bone4_pose_buffer;
                            *(s32 *)&moby->frame = 0; /* and next_frame, seq, next_seq */
                        } else if (boots != 0) {
                            /* The boots are as big as the feet are now, so their pose is made with feet of normal
                               size (assumed). */
                            scratch.saved[0] = *((VecQuad *)l00_hero_item_pair_scale_state);
                            scratch.saved[1] = *((VecQuad *)(l00_hero_item_pair_scale_state + sizeof(struct HeroEase)));
                            hero_joint_eases[HERO_JOINT_FOOT_1].scale3.f[0] = 1.0f;
                            hero_joint_eases[HERO_JOINT_FOOT_1].scale3.f[1] = 1.0f;
                            hero_joint_eases[HERO_JOINT_FOOT_1].scale3.f[2] = 1.0f;
                            hero_joint_eases[HERO_JOINT_FOOT_2].scale3.f[0] = 1.0f;
                            hero_joint_eases[HERO_JOINT_FOOT_2].scale3.f[1] = 1.0f;
                            hero_joint_eases[HERO_JOINT_FOOT_2].scale3.f[2] = 1.0f;
                            if (j == 0) {
                                pack_pose(l00_hero_item_28_29_primary_joint_selection,
                                          l00_hero_item_28_29_primary_packed_pose, moby->pclass, 0, 0);
                                moby->cur_frame_data = l00_hero_item_28_29_primary_packed_pose;
                                moby->next_frame_data = l00_hero_item_28_29_primary_packed_pose;
                            } else {
                                pack_pose(l00_hero_item_28_29_secondary_joint_selection,
                                          l00_hero_item_28_29_secondary_packed_pose, moby->pclass, 0, 0);
                                moby->cur_frame_data = l00_hero_item_28_29_secondary_packed_pose;
                                moby->next_frame_data = l00_hero_item_28_29_secondary_packed_pose;
                            }
                            *(s32 *)&moby->anim_time = 0;
                            *(s32 *)&moby->frame = 0; /* and next_frame, seq, next_seq */
                            *((VecQuad *)l00_hero_item_pair_scale_state) = scratch.saved[0];
                            *((VecQuad *)(l00_hero_item_pair_scale_state + sizeof(struct HeroEase))) = scratch.saved[1];
                        }
                    } else {
                        MobyAnimAdvance(moby);
                        if ((STEADY_HELD_ITEMS == 0) || (i != 0))
                            matrix_to_euler(JOINT_MATRIX(joint), &moby->rot);
                        else
                            update_hero_item_rotation_from_history(moby, (u8 *)((joint * 64) + ((s32)joint_mtx)));
                        moby_build_matrix(moby);
                        if (gCheats[CHEAT_MIRRORED_HERO])
                            FastVecCross(&moby->rot_row2, &moby->rot_row0, &moby->rot_row1);
                        refresh_moby_spatial_bounds_from_basis(moby);
                        moby->flags |= MOBY_NO_UPDATE | MOBY_NO_BOUNDS;
                    }
                }
            }
            /* The glow of the pack. */
            if ((i == 3) && (j == 1) && (moby != 0)) {
                struct Hero *p = &g_hero;
                if (p->items[3].glow_moby == 0) {
                    p->items[3].glow_moby = CreateMoby(PACK_GLOW_CLASS);
                    if (p->items[3].glow_moby != 0) {
                        p->items[3].glow_moby->glow_color = 0x801432D7;
                        created = p->items[3].glow_moby;
                        qcopy(&created->pos, &p->motion.pos);
                        qcopy(&created->rot, &p->motion.rot);
                        created->draw_dist = 64;
                        p->items[3].glow_moby->visible = 1;
                        p->items[3].glow_moby->update_dist = 0;
                        p->items[3].glow_moby->flags = 0;
                        p->items[3].glow_moby->scale *= 1.3f;
                        moby_build_matrix(p->items[3].glow_moby);
                    }
                }
                if (p->items[3].glow_moby != 0) {
                    effect = p->items[3].glow_moby;
                    if (((effect->flags ^ MOBY_HIDDEN) & MOBY_HIDDEN) != 0) {
                        get_moby_joint_matrix_in_level(moby, 6, glow_matrix);
                        qcopy(&p->glow_pos[3], glow_matrix[3]);
                        enqueue_hero_glow_draw_callback_once();
                        qcopy(&effect->pos, glow_matrix[3]);
                        copy_matrix3x4(&effect->rot_row0, glow_matrix);
                        moby_build_matrix(effect);
                        effect->spawn_frame = p->moby->spawn_frame;
                        random_range = scale_ticks(120);
                        wave =
                            FastSin((((((f32)(level_frame_counter % random_range)) / IntToFloat(random_range)) * 2.0f) *
                                     DEG(180)) +
                                    (-DEG(180)));
                        color_red = truncate_float_to_s32(wave * 90.0f);
                        color_green = truncate_float_to_s32(wave * 50.0f);
                        color_blue = truncate_float_to_s32(wave * 10.0f);
                        red = color_red + 215;
                        if (red > 255)
                            red = 255;
                        effect->flags |= MOBY_GLOWS;
                        effect->glow_color =
                            (((color_blue + 20) << 16) | (0x80000000 | ((color_green + 50) << 8))) | red;
                    }
                }
            }
        }
    }
}
extern char hero_globals_base[];


/* ---- Changing items ---- */

/* Empties slot i and deletes its moby. A moby that does not know yet that it goes away runs once more first, with the
   slot at HERO_ITEM_RELEASED, so that it can stop its effects. In the hand no new one is spawned until respawn_frame is
   over. The plain pack on the back stays. */
void clear_hero_item_slot(int i, int respawn_frame) {
    Hero *r = HERO_AT_SLOT(&g_hero, i);
    Hero *s;
    r->items[0].respawn_frame = respawn_frame;
    if (r->items[0].state != HERO_ITEM_RELEASED) {
        Moby *item = r->items[0].moby;
        r->items[0].state = HERO_ITEM_RELEASED;
        if (item != 0) {
            int moby_state = item->state;
            if (moby_state != MOBY_FREE) {
                if (moby_state != MOBY_DELETED) {
                    void (*update)(Moby *) = item->update;
                    if (update != 0)
                        update(item);
                }
            }
        }
    }
    s = HERO_AT_SLOT(&g_hero, i);
    s->items[0].state = HERO_ITEM_EMPTY;
    s->items[0].item_id = 0;
    if (s->items[0].moby != 0) {
        DeleteMoby(s->items[0].moby);
        s->items[0].moby = 0;
    }
    if (s->items[0].moby2 != 0) {
        if (i == 3)
            return;
        DeleteMoby(s->items[0].moby2);
        s->items[0].moby2 = 0;
    }
}

/* A heavy item (ITEM_*) makes the hero bend under it for a moment after a switch. */
void set_hero_condition_animation_timer_for_item(int item) {
    struct Hero *hero;

    switch (item) {
        case ITEM_SUCK_CANNON:
        case ITEM_DEVASTATOR:
        case ITEM_VISIBOMB:
        case ITEM_PYROCITOR:
        case ITEM_RYNO:
            hero = &g_hero;
            hero->condition_anim = CONDITION_HEAVY_ITEM;
            hero->condition_anim_timer = scale_ticks(70);
            break;
    }
}
/* The hero holds a new item (ITEM_*) up for a moment: the guns and big tools. */
void set_hero_item_switch_timer_for_item(int item) {
    switch (item) {
        case ITEM_SUCK_CANNON:
        case ITEM_DEVASTATOR:
        case ITEM_VISIBOMB:
        case ITEM_TAUNTER:
        case ITEM_BLASTER:
        case ITEM_PYROCITOR:
        case ITEM_WALLOPER:
        case ITEM_TESLA_CLAW:
        case ITEM_HYDRODISPLACER:
        case ITEM_RYNO:
        case ITEM_TRESPASSER:
            g_hero.item_hold_up_timer = scale_ticks(70);
            break;
    }
}

extern int level_game_mode MACRO_ADDR;
/* Whether the hero can put the Hologuise on now: they are Ratchet, not in a cutscene, on their way to one or in the
   water (in_water), and stand, run, fall, or make a normal or double jump. */
int Hero_CanUseGadget(void) {
    struct Hero *g;
    if (get_hero_target_pose_status() == 0 && level_game_mode == GAME_MODE_PLAY) {
        g = &g_hero;
        if (g->vehicle_mode == HERO_AS_RATCHET) {
            if ((unsigned)g->state.control_mode < HERO_MODE_LEDGE || g->state.current == HERO_STATE_JUMP ||
                g->state.current == HERO_STATE_RUN_JUMP || g->state.current == HERO_STATE_DOUBLE_JUMP) {
                struct Hero *h = &g_hero;
                return h->in_water == 0;
            }
        }
    }
    return 0;
}
extern int is_hero_in_water_or_dying();

extern char help_stats_base[] NOT_SDA;
extern int wrench_in_hand MACRO_ADDR;

extern int thruster_pack_chosen MACRO_ADDR;

/* Slot i of the hero. KEPT: items[i] adds in another order. */
#define ITEM_SLOT(hero, i) (((Hero *)((char *)(hero) + (i) * sizeof(HeroItemSlot)))->items[0])

extern unsigned char item_available[];
extern struct PadState g_controller_state;

/* Changes the item of slot i when something asks for it. The order: the Wrench (Square, or forced), the last weapon
   (Circle), what the place needs (Magneboots on magnet ground, Grindboots on a rail, the O2 Mask and Hydro-Pack in
   water), the old item back after that, the Hologuise, and then pending_item, which the menus set. In saved_item and
   pending_item ITEM_TAKE_OFF stands for an empty slot. The old moby is put away first; hero_update_items does the
   rest. */
void hero_switch_item(int i){
#define HERO_LEVEL 0
#include "overlays/shared/hero_features.h"
#define chosen_item_ids (&chosen_items)
#include "overlays/shared/hero_switch_item.inc"
#undef HERO_LEVEL
#undef chosen_item_ids
}
#define SLOT(i) (HERO_AT_SLOT(&g_hero, i)->items[0])
extern void hero_switch_item(int);

extern void clear_hero_item_slot(int, int);

/* HeroEase.kind: the joint belongs to the item in slot 0 (get_hero_easing_moby_by_kind). */
#define EASE_ITEM_IN_HAND 5

/* The hero's seven item slots: switches items, puts old ones away, and runs the update of each item's moby. Mobys in
   slots are not in the list of mobys to update, so that they come after the hero moved. */
void hero_update_items(void) {
    int i;
    int k;
    struct Moby *item;

    for (i = 0; i < 7; i++) {
        item = SLOT(i).moby;
        if (item != 0) {
            switch (SLOT(i).state) {
                case HERO_ITEM_READY:
                    SLOT(i).ready_frames++;
                    hero_switch_item(i);
                    /* What the item bends by itself: the recoil of a gun, say. */
                    if (i == 0) {
                        for (k = 0; k < 3; k++) {
                            if (g_hero.item_eases[k].attach_joint != -1) {
                                g_hero.item_eases[k].kind = EASE_ITEM_IN_HAND;
                                update_hero_easing_record(&g_hero.item_eases[k]);
                            }
                        }
                    }
                    /* Sequence 0 is how it comes out, 1 how it is held (assumed). */
                    if ((item->anim_flags & MOBY_ANIM_LOOPED) && item->next_seq == 0) {
                        MobyBlendAnimation(item, 1, 0, 2);
                    }
                    break;
                case HERO_ITEM_RELEASED:
                    SLOT(i).released_frames++;
                    /* The back and the head finish their animation first. */
                    if ((item->anim_flags & MOBY_ANIM_LOOPED) || i == 1 || i == 0) {
                        clear_hero_item_slot(i, rendered_frame_count + 2);
                    }
                    break;
            }
            if (item != 0 && item->state != MOBY_FREE && item->state != MOBY_DELETED) {
                if (i != 6 && item->update != 0) {
                    item->update(item);
                }
            }
        } else {
            hero_switch_item(i);
        }
    }
}
#undef SLOT
extern void spawn_hero_item_mobies();
extern void update_hero_item_mobys();

extern void update_hero_and_equipped_item_glows();
extern void hero_update_items();

/* Updates everything about the hero's items each frame: first what may be switched or used now, then the mobys. The
   Wrench folds away (hide_wrench) where both hands are needed. */
void update_hero_equipped_items(void) {
    struct Hero *g = &g_hero;
    if (g->magnet_mode == 1 || (unsigned)(g->state.control_mode - HERO_MODE_OLD_HOVERBOARD) < 2 ||
        is_hero_in_water_or_dying()) {
        struct Hero *q = &g_hero;
        q->item_select_blocked = 1;
        q->item_use_locked = 1;
    }
    if (is_hero_in_water_or_dying()) {
        struct Hero *q = &g_hero;
        q->hide_wrench = 1;
    } else {
        struct Hero *h = &g_hero;
        if (h->state.control_mode == HERO_MODE_OLD_HOVERBOARD ||
            (h->state.control_mode == HERO_MODE_HOVERBOARD || h->state.control_mode == HERO_MODE_LEDGE) ||
            h->state.current == HERO_STATE_WATER_JUMP) {
            struct Hero *q = &g_hero;
            q->hide_wrench = 1;
        } else {
            h->hide_wrench = 0;
        }
    }
    spawn_hero_item_mobies();
    update_hero_item_mobys();
    animate_hero_slot4_and_slot5_visuals();
    update_hero_and_equipped_item_glows();
    hero_update_items();
}

/* ---- Who the player plays as ---- */

extern void cancel_hero_item_animation(void);

extern void update_hero_collision_capsule_dimensions();

/* Makes the player somebody else than Ratchet: mode is HERO_AS_*, body the moby to play as, and state the one to start
   in. Ratchet's own moby stays, without collision. */
void enter_hero_vehicle_mode(int mode, int state, char *body){
#define HERO_LEVEL 0
#include "overlays/shared/hero_features.h"
#include "overlays/shared/hero_enter_vehicle.inc"
#undef HERO_LEVEL
}

/* Makes the player Ratchet again: gives the old health and Ratchet's own moby back, and lets them stand. */
void exit_hero_vehicle_mode(void){
#define HERO_LEVEL 0
#include "overlays/shared/hero_features.h"
#include "overlays/shared/hero_exit_vehicle.inc"
#undef HERO_LEVEL
}


/* ---- Hits ---- */

/* Makes a push v as strong as it should be. When it came with a strength of its own (HIT_PUSH_MARK) that is multiplied
   by along and up; else those are the speeds, on the ground and up. */
void hero_knockback(float *v, int has_strength, float along, float up) {
    if (has_strength) {
        v[0] *= along;
        v[1] *= along;
        v[2] *= up;
    } else {
        vec_set_length_xy(v, v, along);
        v[2] = up;
    }
}

extern s32 level_game_mode MACRO_ADDR;
extern struct HitMessage moby_hits[];
extern s32 g_current_level_index MACRO_ADDR;

extern s32 hero_hit_count MACRO_ADDR;
extern u8 hero_pos[];
extern f32 g_frame_time MACRO_ADDR;
extern u8 hero_velocity[];
s32 truncate_float_to_s32(f32);

void func_L00_00217570_113A0(s32, s32) __asm__("func_L00_00217570");

void func_L00_00211338_113A0(void *, s32, f32, f32) __asm__("func_L00_00211338");

/* Looks for a hit on the hero and answers it: takes the health of a vehicle, pushes the hero away and starts the hurt
   state. Returns 1 when hurt. With arg 0 it only looks, but still counts the hit.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/ui_help_0020c758.c, FUN_L00_00210ce8. */
s32 hero_check_damage(s32 arg){
#define HERO_LEVEL 0
#include "overlays/shared/hero_features.h"
#include "overlays/shared/hero_check_damage.inc"
#undef HERO_LEVEL
}

extern s32 hero_death_count MACRO_ADDR;
extern s32 hero_respawn_counts_by_level[];
extern s32 hero_respawn_counts_by_level_and_source_category[][16];
extern s32 mission_death_counts[];
extern s32 level_15_mine_77_respawn_flag MACRO_ADDR;

/* The hero died: counts it, for the level and for the mission of the moby that did it, and fades to black.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/ui_help_0020c758.c, FUN_L00_00211250. */
void count_hero_death(void) {
    s32 level = g_current_level_index;
    Moby *killer;
    hero_respawn_counts_by_level[level]++;
    hero_death_count++;
    if (g_hero.damage_source_moby != 0 && g_hero.damage_source_moby->oclass == MOBY_CLASS_MINE_77 &&
        level == LEVEL_QUARTU) {
        level_15_mine_77_respawn_flag = 1;
    }
    clear_help_record_high_bits();
    killer = g_hero.damage_source_moby;
    if (killer != 0 && killer->mission != MISSION_NONE) {
        hero_respawn_counts_by_level_and_source_category[g_current_level_index][killer->mission]++;
        mission_death_counts[killer->mission]++;
    }
    FadeToBlack(scale_ticks(16));
    g_hero.fall_fade_pending = 1;
}
/* Whether moby m is the Wrench. */
int is_wrench_moby(Moby *m) {
    if (m == 0)
        return 0;
    return m->oclass == MOBY_CLASS_WRENCH;
}
extern float g_frame_scale_sq MACRO_ADDR;
extern float g_frame_time MACRO_ADDR;

/* ---- The frame of the hero ---- */

/* Picks the size of the hero's collision capsule by who the player is and by the state, and eases it there. Close to a
   wall, nearer than half the radius, it keeps its size, so that it does not grow into the wall (assumed).
   Adapted from Lombyte's project (GPL-3.0) for PAL: overlays/shared/ui_help_0020c758.c, FUN_L00_00211380. */
void update_hero_collision_capsule_dimensions(void){
#define HERO_LEVEL 0
#include "overlays/shared/hero_features.h"
#include "overlays/shared/hero_capsule_size.inc"
#undef HERO_LEVEL
}

extern float get_capped_hero_stick_magnitude_a(void) __asm__("func_L00_00211EE8");


/* Whether a button is held, 0 or 1. bit is its number in PadState.raw_held: 12 up, 13 right, 14 down, 15 left. */
#define RAW_HELD_BIT(raw, bit) (((raw) >> (bit)) & 1)

/* The hero's frame: reads the stick (or the D-pad when the stick is near its centre), runs the state of the hero, which
   moves them, and stores the new heading and position in their histories of 32 frames. */
void hero_update(void) {
    int raw;
    int right;
    int x;
    int down;
    int y;

    g_hero.gravity_mode = resolve_hero_gravity_mode();
    g_hero.stick_magnitude = get_capped_hero_stick_magnitude_a();
    g_hero.moby_ahead = 0;
    g_hero.stick_x = g_controller_state.analog[2];
    g_hero.stick_y = g_controller_state.analog[3];
    if (vector_length_xy(&g_hero.stick_x) < 0.25f) {
        raw = g_controller_state.raw_held;
        right = RAW_HELD_BIT(raw, 13);
        x = RAW_HELD_BIT(raw, 15);
        x = right - x;
        g_hero.stick_x = (float)x;
        down = RAW_HELD_BIT(raw, 14);
        y = RAW_HELD_BIT(raw, 12);
        y = down - y;
        g_hero.stick_y = (float)y;
    }
    hero_update_movement();
    g_hero.yaw_history[g_hero.yaw_history_index] = g_hero.motion.rot.f[2];
    g_hero.yaw_history_index = (g_hero.yaw_history_index + 1) % 32;
    g_hero.yaw_ring_count = g_hero.yaw_ring_count + 1;
    if (g_hero.yaw_ring_count > 32) {
        g_hero.yaw_ring_count = 32;
    }
    qcopy_nc(&g_hero.pos_history[g_hero.pos_history_index], &g_hero.motion.pos);
    g_hero.pos_history_index = (g_hero.pos_history_index + 1) % 32;
    g_hero.pos_history_count = g_hero.pos_history_count + 1;
    if (g_hero.pos_history_count > 32) {
        g_hero.pos_history_count = 32;
    }
    euler_to_matrix(&g_hero, &g_hero.motion.rot);
    set_identity_matrix(g_hero.inv_rot_matrix);
    matrix_from_basis_rows(g_hero.inv_rot_matrix, &g_hero);
    update_hero_collision_capsule_dimensions();
    update_hero_motion_and_collision_probes();
    update_hero_timers_and_reach_state();
}

/* How far the stick is pushed, 0 to 1. */
float get_capped_hero_stick_magnitude(void) {
    float len = vector_length_xy(&g_hero.stick_x);

    if (1.0f < len) {
        len = 1.0f;
    }
    return len;
}
/* Whether the hero's animation passed that frame in this frame of the game. */
int test_hero_animation_frame_window(float frame) {
    struct Hero *hero = &g_hero;
    float now = hero->anim_frame;

    if (frame < now) {
        if (now - frame <= hero->anim_frame_delta) {
            return 1;
        }
    }
    return 0;
}
extern char hero_globals_base[];

/* ---- Stick, turning and speed ---- */

/* Stops the hero: no speed, and none to ease to. */
void clear_hero_target_and_ground_speeds(void) {
    struct Hero *hero = &g_hero;
    hero->target_speed = 0.0f;
    hero->ground_speed = 0.0f;
}
extern float camera_yaw;


/* How stick_target reads the stick. Our names. */
enum StickMode {
    STICK_STRAIGHT = 1, /* nearly straight counts as straight */
    STICK_4_WAYS = 2,
    STICK_8_WAYS = 3,
    STICK_FROM_HERO = 4 /* up is where the hero looks, not where the camera does */
};

/* Turns the stick into the way the hero should go: move_yaw, move_dir and target_speed, which is scale times how far
   the stick is pushed. Let go, it is where the hero looks and no speed. mode is an enum StickMode, or 0.
   Adapted from Lombyte's project (GPL-3.0) for PAL: overlays/shared/ui_help_0020c758.c, FUN_L00_002118c8. */
void stick_target(float scale, int mode) {
    Vec4 stick;
    Hero *hero;
    float len;
    float x, y;

    Hero *hero_in = &g_hero;

    stick.f[1] = hero_in->stick_y;
    stick.f[0] = hero_in->stick_x;
    if (mode == STICK_STRAIGHT) {
        if (absolute_float(stick.f[1]) > 0.7f && absolute_float(stick.f[0]) < 0.12f) {
            stick.f[0] = 0.0f;
        }
        if (absolute_float(stick.f[0]) > 0.7f && absolute_float(stick.f[1]) < 0.12f) {
            stick.f[1] = 0.0f;
        }
    }
    len = vector_length_xy(&stick);
    if (len > 1.0f) {
        divide_vector_xyz(&stick, &stick, len);
    }
    if (stick.f[0] == 0.0f && stick.f[1] == 0.0f) {
        Vec4 forward;
        Hero *idle = &g_hero;
        idle->target_speed = 0.0f;
        if (idle->gravity_mode) {
            idle->motion.move_yaw = compute_hero_ground_aligned_heading();
        } else {
            idle->motion.move_yaw = idle->motion.rot.f[2];
        }
        forward.q = 0;
        forward.f[0] = 1.0f;
        transform_vector_by_basis(&g_hero.motion.move_dir, &forward, &g_hero.moby->rot_row0);
        return;
    }
    hero = &g_hero;
    hero->motion.move_yaw = fast_atan2(-stick.f[1], -stick.f[0]);
    if (mode == STICK_4_WAYS) {
        hero->motion.move_yaw =
            IntToFloat(truncate_float_to_s32((hero->motion.move_yaw + DEG(180)) * 0.63662f /* 2/pi */ + 0.5f) & 3) *
                DEG(90) -
            DEG(180);
    }
    if (mode == STICK_8_WAYS) {
        hero->motion.move_yaw =
            IntToFloat(truncate_float_to_s32((hero->motion.move_yaw + DEG(180)) * 1.27324f /* 4/pi */ + 0.5f) & 7) *
                0.785398f /* KEPT: DEG(45) is one bit off */
            - DEG(180);
    }
    if (mode == STICK_FROM_HERO) {
        hero->motion.move_yaw = FastAddRots(hero->motion.move_yaw, hero->motion.rot.f[2]);
    } else {
        hero->motion.move_yaw = FastAddRots(hero->motion.move_yaw, camera_yaw);
    }
    /* The same in space, for walking on walls: stick up is away from the camera. */
    x = stick.f[0];
    y = stick.f[1];
    stick.f[1] = -x;
    stick.f[0] = -y;
    stick.f[2] = stick.f[3] = 0.0f;
    if (gCheats[CHEAT_MIRRORED_LEVELS]) {
        stick.f[1] = x;
    }
    transform_vector_by_basis(&g_hero.motion.move_dir, &stick, player_camera_matrix);
    g_hero.target_speed = scale * vector_length_xy(&stick);
}
extern HeroSpeedStep hero_speed_steps[];
extern void stick_target(float, int);

/* The speed the stick asks for: a walk when it is pushed a little, else a run. In magnet boots it is 3.5 a second times
   the stick but at least 2, and wading 0.8 times the normal one but at least 2.5. */
void update_hero_target_speed_from_stick(void) {
#define HERO_LEVEL 0
#include "overlays/shared/hero_features.h"
#define stick_target_v(mode, scale) stick_target(scale, mode)
#include "overlays/shared/hero_stick_speed.inc"
#undef HERO_LEVEL
#undef stick_target_v
}

extern char hero_globals_base[] NOT_SDA;

/* Turns the hero by the angles x, y and z, about the hero's own axes. */
void apply_hero_rotation_offset(float x, float y, float z) {
    float angles[3];
    float turn[16], hero[16];
    angles[0] = x;
    angles[1] = y;
    angles[2] = z;
    euler_to_matrix(turn, angles);
    euler_to_matrix(hero, hero_motion_rotation_for_local_pivot);
    multiply_matrix(hero, hero, turn);
    matrix_to_euler(hero, hero_motion_rotation_for_local_pivot);
}
extern float SpringAngle_v(char *, char *, int, float, float, float, float) __asm__("func_L00_0025CCF0");

/* Turns the hero toward move_dir where gravity is not down: the angle is taken in the plane the hero stands on. */
void turn_hero_toward_transformed_move_direction(int mode, float stiffness, float damping, float max_speed) {
    Vec4 local_dir;
    Vec4 turned;
    char *move_dir = hero_globals_base + 3981; /* KEPT: Hero.motion.move_dir; the fields below go from it */
    float zero = 0.0f;
    float yaw;
    transform_vector(&local_dir, move_dir, move_dir - 304 /* inv_rot_matrix */);
    yaw = fast_atan2(local_dir.f[0], local_dir.f[1]);
    turned.f[0] = zero;
    *(float *)(move_dir + 24 /* yaw_error */) =
        SpringAngle_v((char *)&turned, move_dir + 20 /* yaw_rate */, mode, yaw, stiffness, damping, max_speed);
    apply_hero_rotation_offset(zero, zero, turned.f[0]);
}
extern void turn_hero_toward_transformed_move_direction(int, float, float, float);
/* Turns the hero toward move_yaw with a spring, max_speed a frame at most. mode goes to SpringAngle. */
void turn_to(int mode, float stiffness, float damping, float max_speed) {
    struct Hero *hero = &g_hero;
    if (hero->gravity_mode != HERO_GRAVITY_WORLD_DOWN) {
        turn_hero_toward_transformed_move_direction(mode, stiffness, damping, max_speed);
    } else {
        hero->motion.yaw_error = SpringAngle_v((char *)&hero->motion.rot.f[2], (char *)&hero->motion.yaw_rate, mode,
                                               hero->motion.move_yaw, stiffness, damping, max_speed);
    }
}
extern float g_frame_time MACRO_ADDR;
extern void turn_to(int, float, float, float);
/* Turns the hero while they stand and use an item: slowly, but up to twice as fast with the Pyrocitor. */
void turn_hero_toward_move_direction_for_item(void) {
    float stiffness, damping, max_speed;
    if (hero_slot_item_id(0) == ITEM_PYROCITOR) {
        stiffness = g_frame_scale_sq * 0.006f;
        damping = g_frame_scale_sq * 0.07f;
        max_speed = g_frame_time * DEG(800);
    } else {
        stiffness = g_frame_scale_sq * 0.002f;
        damping = g_frame_scale_sq * 0.07f;
        max_speed = g_frame_time * DEG(400);
    }
    turn_to(0, stiffness, damping, max_speed);
}
/* Turns the hero while walking or running: faster the further the stick is pushed, slower with a gun in use. */
void turn_hero_toward_move_direction_with_stick_scale(void) {
    struct Hero *hero = &g_hero;
    float stiffness, damping, max_speed, scale;
    int item;
    scale = (hero->stick_magnitude + 1.0f) * 0.5f;
    stiffness = g_frame_scale_sq * 0.019f * scale;
    max_speed = g_frame_time * DEG(570) * scale;
    damping = g_frame_scale_sq * 0.1f;
    if (hero->run_quick_turn != 0) {
        stiffness = stiffness * 1.1f;
        max_speed = max_speed * 1.2f;
    }
    item = hero_slot_item_id(0);
    if (item >= ITEM_BLASTER && (item < ITEM_MINE_GLOVE || item == ITEM_MORPH_O_RAY)) {
        if (hero->item_anim_active != 0) {
            stiffness = g_frame_scale_sq * 0.003f;
            damping = g_frame_scale_sq * 0.04f;
            max_speed = g_frame_time * DEG(250);
        }
    }
    turn_to(0, stiffness, damping, max_speed);
}

/* Eases ground_speed to target_speed, by up at most when it grows and by down when it falls. */
void speed_step(float up, float down) {
    struct Hero *hero = &g_hero;
    float target = hero->target_speed;

    if (hero->ground_speed < target) {
        ApproachValue(&hero->ground_speed, target, up);
    } else {
        ApproachValue(&hero->ground_speed, target, down);
    }
}

/* Points the velocity along heading with the length of ground_speed. Above pi, and always
   when walking on walls, it is the way the hero faces. */
void set_planar_vel(float heading) {
    struct Hero *hero = &g_hero;
    float yaw;
    float speed;
    float velocity[4];

    yaw = hero->motion.rot.f[2];
    if (heading <= DEG(180)) {
        yaw = heading;
    }
    speed = hero->ground_speed;

    if (hero->gravity_mode != HERO_GRAVITY_WORLD_DOWN) {
        float matrix[16];
        float forward[4];

        forward[0] = FastCos(0.0f) * speed;
        forward[1] = FastSin(0.0f) * speed;
        forward[2] = 0.0f;

        euler_to_matrix(matrix, &hero->moby->rot);
        transform_vector(forward, forward, matrix);

        qcopy(velocity, forward);
    } else {
        BuildSphericalOffset(velocity, speed, yaw, hero->ground_pitch.f);
    }

    qcopy(&g_hero.motion.velocity, velocity);
}
extern float g_frame_time_sq MACRO_ADDR;

/* ---- Walls and the ground ---- */

/* Stops the hero from going up a steep wall by jumping at it, while they are off the ground by less than 0.15 and go
   up: takes out the speed into the wall, and pulls them down with 108 a second squared. */
void correct_hero_airborne_wall_velocity(void) {
    struct Hero *hero = &g_hero;
    float normal[4] __attribute__((aligned(16)));
    float into_wall;

    if (hero->air_frames.s != 0 && hero->ground_distance < 0.15f) {
        if (0.0f < hero->motion.displacement.f[2] && hero->wall_hit != 0 && 0.0f < hero->wall_contact_normal.f[2]) {
            if (fast_atan2(hero->wall_contact_normal.f[2], vector_length_xy(&hero->wall_contact_normal)) >= DEG(50)) {
                qcopy(normal, &hero->wall_contact_normal);
                normal[2] = 0.0f;
                sceVu0Normalize(normal, normal);
                into_wall = -hero->motion.velocity.f[0] * normal[0] - hero->motion.velocity.f[1] * normal[1];
                if (into_wall > 0.0f) {
                    FastVecScale(normal, normal, into_wall);
                    FastVecAdd(&hero->motion.velocity, &hero->motion.velocity, normal);
                    hero->motion.velocity.f[2] -= g_frame_time_sq * 54.0f * 2.0f;
                }
            }
        }
    }
}

/* Looks for a wall ahead and takes out the speed into it, so that the hero slides along. A wall is steeper than 50
   degrees, or slippery ground. It looks along the speed, or with use_facing where the hero faces.
   Adapted from Lombyte's project (GPL-3.0) for PAL: overlays/shared/ui_help_0020c758.c, FUN_L00_00212318. */
void clip_hero_velocity_against_probed_surfaces(int use_facing){
#define HERO_LEVEL 0
#include "overlays/shared/hero_features.h"
#include "overlays/shared/hero_clip_velocity.inc"
#undef HERO_LEVEL
}

/* A line through the hero for looking for the ground: from above to below, both heights over the feet. With
   along_gravity up is away from gravity, else it is up in the world, and the line never goes under height 0.
   Adapted from Lombyte's project (GPL-3.0) for PAL: overlays/shared/ui_help_0020c758.c, FUN_L00_002126b8. */
void hero_get_collision_ray_endpoints(Vec4 *start, Vec4 *end, int along_gravity, float above, float below) {
    Vec4 offset[2];
    if (along_gravity) {
        char *gravity = hero_gravity_dir;
        char *pos = gravity - 528; /* KEPT: back from Hero.gravity_dir to motion.pos */
        vec_scale_to_length(&offset[0], gravity, -below);
        FastVecAdd(end, pos, &offset[0]);
        vec_scale_to_length(&offset[0], gravity, -above);
        FastVecAdd(start, pos, &offset[0]);
        offset[1] = *start;
        clip_negative_segment_endpoint_xyz(&offset[1], end);
    } else {
        qcopy(&offset[0], (char *)&hero_pos);
        qcopy(end, &offset[0]);
        end->f[2] += below;
        if (end->f[2] < 0.0f)
            end->f[2] = 0.0f;
        qcopy(start, &offset[0]);
        start->f[2] += above;
    }
}
extern s32 g_current_level_index MACRO_ADDR;


/* Finds the ground under the hero and everything about it: how far, how steep, what it is made of, the moby it
   belongs to, and whether the hero stands on it. Then the height and slope under each foot, for the leg poses.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/ui_help_0020c758.c, FUN_L00_002127b8. */
void update_hero_ground_contact_and_surface_slopes(void){
#define HERO_LEVEL 0
#include "overlays/shared/hero_features.h"
#include "overlays/shared/hero_ground_contact.inc"
#undef HERO_LEVEL
}

extern float Spring_r(float *p, float t, float *v, float u1, float u2, float eps) __asm__("func_L00_0025C918");

/* Lifts a hero who is in the ground back onto it: at once when they are no deeper than one frame of falling and not
   close to a wall, else with a spring, so that a step up looks smooth. When walking on walls it is the other way round:
   at once when they are deeper than they moved in this frame, else a part of the way, by at most 0.05 a frame when they
   are less than 0.21 deep. */
void correct_hero_ground_penetration(void) {
    Hero *hero = &g_hero;
    float up[4];
    if (hero->gravity_mode != HERO_GRAVITY_WORLD_DOWN) {
        float speed = FastVecDot(&hero->motion.velocity, &hero->ground_normal);
        float distance;
        float lift;
        if (hero->air_frames.s != 0)
            return;
        distance = hero->ground_distance;
        if (!(distance < 0.0f))
            return;
        if (distance < speed + 0.0001f || hero->state.current == HERO_STATE_OLD_HOVERBOARD) {
            qcopy(&hero->motion.pos, &hero->ground_point);
            return;
        }
        FastVecSub(up, &hero->ground_point, &hero->motion.pos);
        lift = FastVecLength(up);
        if (lift < frame_scale * 0.21f) {
            if (frame_scale * 0.05f < lift)
                lift = frame_scale * 0.05f;
        } else {
            lift = lift * 0.5f;
        }
        vec_scale_to_length(up, up, lift);
        FastVecAdd((char *)&hero_pos, (char *)&hero_pos, up);
    } else {
        if (hero->air_frames.s == 0 && hero->motion.pos.f[2] < hero->ground_z.f) {
            float depth = absolute_float(hero->motion.pos.f[2] - hero->ground_z.f);
            float fall_step = absolute_float(hero->motion.velocity.f[2]) + 0.01f;
            if (depth < fall_step) {
                if (hero->wall_hit != 0) {
                    float wall_distance = vec_distance_xy(&hero->wall_contact_point, &hero->motion.pos);
                    if (hero->capsule_radius * 0.5f < wall_distance) {
                        hero->motion.pos.f[2] = hero->ground_z.f;
                        return;
                    }
                } else {
                    hero->motion.pos.f[2] = hero->ground_z.f;
                    return;
                }
                Spring_r(&hero->motion.pos.f[2], hero->ground_z.f, &hero->ground_spring_velocity,
                         g_frame_scale_sq * 0.057f, g_frame_scale_sq * 0.3f, g_frame_time * 2.0f);
            } else {
                float fell = hero->motion.displacement.f[2];

                /* Takes back the fall of this frame first. */
                if (fell < 0.0f) {
                    float z_before = hero->motion.pos.f[2] - fell;
                    float ground_z = hero->ground_z.f;
                    hero->motion.pos.f[2] = z_before;
                    if (ground_z < z_before)
                        hero->motion.pos.f[2] = ground_z;
                }
                Spring_r(&g_hero.motion.pos.f[2], g_hero.ground_z.f, &g_hero.ground_spring_velocity,
                         g_frame_scale_sq * 0.057f, g_frame_scale_sq * 0.3f, g_frame_time + g_frame_time);
            }
        } else {
            struct Hero *hero = &g_hero;
            hero->ground_spring_velocity = 0.0f;
        }
    }
}
extern char hero_globals_base[];


/* ---- Speed and gravity ---- */

/* Makes move_impulse, a move for this frame only, from its speed, yaw and pitch in the hero: times scale, and then
   shorter by friction. */
void build_scaled_hero_move_impulse(float scale, float friction) {
    float *impulse = g_hero.move_impulse.f;
    float length;
    BuildSphericalOffset(impulse, g_hero.impulse_speed, g_hero.impulse_yaw, g_hero.impulse_pitch);
    FastVecScale(impulse, impulse, scale);
    length = FastVecLength(impulse);
    if (length <= friction) {
        clear_u64_value(impulse);
    } else {
        vec_scale_to_length(impulse, impulse, length - friction);
    }
}

/* How much of v goes the way the hero faces. */
float forward_component(Vec4 *v) {
    struct Hero *hero = &g_hero;
    Vec4 copy;
    float dir[4] __attribute__((aligned(16)));

    copy = *v; /* the whole struct at once, as retail does */
    dir[0] = FastCos(hero->motion.rot.f[2]);
    dir[1] = FastSin(hero->motion.rot.f[2]);
    dir[2] = 0.0f;
    return FastVecDot(&copy, dir);
}

/* Pushes the hero out of what they are in, 8 times at most. Returns 1 when that worked, and -1 when it moved them
   too far; with tries 15, the last call, it then moves them by one radius that way. */
int resolve_hero_current_position_collisions(int tries){
#define HERO_LEVEL 0
#include "overlays/shared/hero_features.h"
#include "overlays/shared/hero_push_out.inc"
#undef HERO_LEVEL
}

extern int resolve_hero_current_position_collisions(int index);

/* Pushes the hero out of what they are in. When that moves them too far, it tries again from where they were a frame
   before, up to 15 frames back. */
void resolve_hero_collisions_with_history(void) {
    Vec4 *pos = (Vec4 *)((char *)&g_hero + 128); /* KEPT: Hero.motion.pos, and the history from it */
    Vec4 *history = (Vec4 *)((char *)pos + 6784);
    int i;

    for (i = 0; i < 16; i++) {
        struct Hero *hero;

        if (resolve_hero_current_position_collisions(i) == 1)
            return;

        hero = &g_hero;
        if (hero->pos_history_count >= 2) {
            (hero->pos_history_count)--;
            hero->pos_history_index = (hero->pos_history_index + 31) % 32;
        }
        qcopy(pos, &history[hero->pos_history_index]);
    }
}

extern void resolve_hero_collisions_with_history(void);
extern void update_hero_ground_contact_and_surface_slopes(void);
extern void correct_hero_ground_penetration(void);

/* Moves the hero by their velocity, and then by the platform they stand on. Each time it pushes them out of walls
   and puts them on the ground. Then it measures how far they really went (resolved_velocity, full_speed, move_slope
   and so on). */
void apply_hero_motion_and_resolve_collisions(void){
#define HERO_LEVEL 0
#include "overlays/shared/hero_features.h"
#include "overlays/shared/hero_move_and_collide.inc"
#undef HERO_LEVEL
}

/* Makes the hero slower or faster: the speed, how far they went in the last frame, and the momentum, times s. */
void scale_hero_motion(float s) {
    char *displacement = hero_displacement; /* KEPT: Hero.motion.displacement; the rest go from it */
    Hero *hero;

    FastVecScale(displacement, displacement, s);
    FastVecScale(displacement + 16, displacement + 16, s); /* resolved_velocity */
    FastVecScale(displacement - 32, displacement - 32, s); /* velocity */
    FastVecScale(displacement + 80, displacement + 80, s); /* momentum */
    hero = (Hero *)(displacement - 256);
    hero->ground_speed = hero->ground_speed * s;
}
/* Steers the velocity toward move_yaw and target_speed, by step at most. The further that is from the way the hero goes
   now, the faster: 1.5 times to the side, up to 3 times back (1.7 while the Thruster-Pack hovers). On walls and round
   things only the speed changes, along the way the hero faces. */
void steer_hero_planar_velocity(float step){
#define HERO_LEVEL 0
#include "overlays/shared/hero_features.h"
#include "overlays/shared/hero_steer_velocity.inc"
#undef HERO_LEVEL
}

/* HeroVelocityKey.value for a key that keeps the velocity of the one before. */
#define KEEP_VELOCITY -999999.0f

/* Adds gravity and the jump to the velocity, up and down only. A double jump goes up at 7 a second for 8 ticks, less
   the higher the hero is over the takeoff, and more with the Thruster-Pack. Any other jump is a push that grows
   while Cross is held in the first 15 ticks (in a jump out of the water also without), until it is good for
   jump_height_max; a move may have velocity keys on top. Then gravity: jump_gravity after the takeoff, and before it
   one frame's worth of 48 a second squared, which keeps the hero on the ground. A jump from a ledge has none for 10
   ticks. Falling has a top speed of 50 a second. */
void hero_integrate_velocity(void) {
    Hero *g = &g_hero;
    float lift;
    float from_takeoff[4] __attribute__((aligned(16)));
    float up_speed;
    int has_thruster;
    Hero *k;
    int no_push;

    if (g->state.current == HERO_STATE_DOUBLE_JUMP) {
        has_thruster = 0;
        lift = g_frame_time * 7.0f;
        if (gHaveHeliPack[0] != 0) {
            if (g->pack_disabled == 0) {
                has_thruster = hero_slot_item_id(3) == ITEM_THRUSTER_PACK;
            }
        }
        if (g_current_level_index != LEVEL_OLTANIS) {
            if (hero_slot_item_id(3) == ITEM_THRUSTER_PACK) {
                Hero *k = &g_hero;
                if (k->state_timer == scale_ticks(5)) {
                    allocate_hero_voice_for_entry(1, 0);
                }
            }
        }
        FastVecSub(from_takeoff, (char *)&hero_pos, (char *)&hero_pos + 896 /* KEPT: Hero.takeoff_pos */);
        {
            float height = gravity_z(from_takeoff);
            if (has_thruster) {
                if (height > 2.7f)
                    lift *= 0.47f;
                else if (height > 2.1f)
                    lift *= 0.7f;
            } else {
                if (height > 2.1f)
                    lift *= 0.45f;
                else if (height > 1.7f)
                    lift *= 0.7f;
            }
        }
        if (hero_slot_item_id(3) == ITEM_THRUSTER_PACK) {
            Hero *k = &g_hero;
            if (k->pack_disabled == 0) {
                lift *= 1.25f;
            }
        }
        {
            struct Hero *h = &g_hero;
            if (h->state_timer < scale_ticks(8)) {
                float speed;
                char *velocity = (char *)&h->motion.velocity;
                speed = gravity_z((float *)velocity);
                up_speed = speed;
                if (speed < lift) {
                    ApproachValue(&up_speed, lift, g_frame_time_sq * 150.0f);
                }
                gravity_set_z((float *)velocity, (float *)velocity, up_speed);
            }
        }
    } else {
        no_push = 0;
        if (g->jump_push == 0.0f && g->jump_push_total == 0.0f)
            no_push = 1;
        if ((pad_held & PAD_CROSS) || no_push != 0 || (k = &g_hero, k->state.current == HERO_STATE_WATER_JUMP)) {
            struct Hero *h = &g_hero;
            if (h->jump_height < h->jump_height_max) {
                if (h->state_timer <= scale_ticks(15)) {
                    h->jump_height += (h->jump_height_max - h->jump_height_start) / (float)h->jump_rise_frames;
                    if (h->jump_height_max < h->jump_height) {
                        h->jump_height = h->jump_height_max;
                    }
                    h->jump_push +=
                        square_root(h->jump_height * 2.0f * h->jump_gravity) - h->jump_push_total - h->jump_push;
                }
            }
        }
        {
            struct Hero *h = &g_hero;
            if (!(h->state_timer < h->takeoff_frame) && 0.0f < h->jump_push) {
                add_hero_up_offset((float *)&h->motion.velocity, (float *)&h->motion.velocity, h->jump_push);
                h->jump_push_total += h->jump_push;
                h->jump_push = 0.0f;
            }
        }
        {
            struct Hero *h = &g_hero;
            if (h->velocity_keys_active != 0) {
                int frame = h->state_timer;
                if (frame >= h->velocity_keys_start_frame && frame < h->velocity_keys_end_frame) {
                    struct HeroKeyedVelocity *keyed = (struct HeroKeyedVelocity *)&h->velocity_keys_start_frame;
                    keyed->frames++;
                    while (1) {
                        if (keyed->key != -1 && keyed->frames < scale_ticks(keyed->keys[keyed->key].frames))
                            break;
                        keyed->frames = 0;
                        keyed->key++;
                        if (keyed->keys[keyed->key].value != KEEP_VELOCITY) {
                            keyed->velocity = keyed->keys[keyed->key].value * g_frame_time_sq;
                        }
                    }
                    if (keyed->frames > 0) {
                        keyed->velocity += keyed->keys[keyed->key].delta * g_frame_time_sq;
                    }
                    add_hero_up_offset((float *)hero_velocity, (float *)hero_velocity, keyed->velocity);
                }
            }
        }
    }
    {
        struct Hero *h = &g_hero;
        int state = h->state.current;
        if ((state == HERO_STATE_LEDGE_JUMP || state == HERO_STATE_CLANK_LEDGE_JUMP) &&
            h->state_timer < scale_ticks(10)) {
            return;
        }
    }
    {
        struct Hero *h = &g_hero;
        if (h->state_timer < h->takeoff_frame) {
            float *velocity = (float *)&h->motion.velocity;
            gravity_set_z(velocity, velocity, 0.0f);
            add_hero_gravity_offset(velocity, velocity, g_frame_time_sq * 48.0f);
        } else {
            float *velocity = (float *)&h->motion.velocity;
            float speed, real_speed, limit;
            add_hero_gravity_offset(velocity, velocity, h->jump_gravity);
            speed = gravity_z(velocity);
            real_speed = gravity_z((float *)&h->motion.resolved_velocity);
            /* Not much faster than the hero really fell in the last frame. */
            limit = real_speed - 0.1f;
            if (speed < limit)
                speed = limit;
            limit = -(g_frame_time * 50.0f);
            if (speed < limit)
                speed = limit;
            {
                int flags = h->tilt_disabled;
                if (flags & 0x100) /* BUG: a byte never has this bit */
                    speed = real_speed;
            }
            gravity_set_z(velocity, velocity, speed);
        }
    }
}
