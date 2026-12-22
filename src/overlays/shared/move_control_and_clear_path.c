/* Helpers of the mobys that walk and of groups of mobys: the first values of MobyWalk, a way past walls from point to
   point (follow_path), counting and calling the mobys of a group, and some small ones. Walkers of nearly every level
   call them. Starts at 0x0026E8E0. */
#include "common.h"
#include "structs/moby.h"
#include "structs/vector.h"
#include "include_asm.h"
#include "structs/hero.h"
#include "structs/cutscene.h"
#include "structs/moby_motion.h"
#include "structs/path.h"
#include "overlays/shared/moby_path_and_manipulators.h"
#include "data/level_01.h"
#include "enums/hero_state.h"
#include "asm_functions/executable.h"
#include "asm_functions/shared_levels.h"
#include "game/moby/mobyfunc.h"
extern Hero g_hero;

/* Fills in a MobyWalk with values that suit a walker of normal size. Its owner sets what differs after this. The
   speeds have to be set: they are 0 here, and max_speed is 2.7, a number for a second where the walk needs one for a
   frame. */
void MoveCtl_Init(MobyWalk *walk) {
    walk->radius = 640;
    walk->height = 1.0f;
    walk->max_step_down = 0.5f;
    walk->max_step_up = 0.5f;
    *(int *)&walk->turn_velocity = 0;
    *(int *)&walk->speed = 0;
    *(int *)&walk->fall_speed = 0;
    walk->max_speed = 2.7f;
    walk->braking = 0.3f;
    walk->acceleration = 0.3f;
    walk->walk_angle = 1.57f; /* a quarter turn */
    walk->arrive_distance = 0.1f;
}
LINKER_REMNANT("asm/overlays", func_L01_0026EFA8);

extern char *novalis_mobys MACRO_ADDR;
typedef struct SignedStateMoby { /* a Moby whose state is below 0 from MOBY_GONE on */
    char pad0[32];
    signed char state; /* 0x20 */
    char pad21[223];
} SignedStateMoby;

/* Counts the mobys of a group that are still there and not in a state; -1 counts them in every state. */
int count_active_moby_group_members(int group, int state) {
    unsigned short *number;
    int n = 0;
    SignedStateMoby *m;

    if (novalis_moby_groups[group] == 0) {
        return 0;
    }
    number = novalis_moby_groups[group];
    do {
        m = (SignedStateMoby *)(((*number & 0x7FFF) << 8) + (int)novalis_mobys); /* 0x8000 marks the last one */
        if (m->state >= 0 && (state == -1 || (unsigned char)m->state != state)) {
            n++;
        }
    } while ((short)*number++ >= 0);
    return n;
}
INCLUDE_ASM("asm/overlays", func_L01_0026EFDC);

extern char *novalis_mobys MACRO_ADDR;

/* Gives a command to every moby of a group. What a number means is up to the class of each. */
void set_group_command(int group, int command) {
    unsigned short *list = novalis_moby_groups[group];
    unsigned short *number;
    if (list != 0) {
        number = list;
        do {
            ((Moby *)novalis_mobys)[*number & 0x7FFF].command = command;
        } while (*(short *)number++ >= 0);
    }
}

/* Puts every moby of a group that is still there in a state. */
void set_moby_list_state(int group, int state) {
    unsigned short *number;
    unsigned short *list = (unsigned short *)novalis_moby_groups[group];
    if (list != 0) {
        number = list;
        do {
            char *m = (char *)(((*number & 0x7FFF) << 8) + (int)novalis_mobys);
            if (m[32] >= 0) { /* Moby.state, below MOBY_GONE */
                m[32] = state;
            }
        } while (*(short *)number++ >= 0);
    }
}

/* Is a moby in view and nearer than a distance? The callers read what FastBSphereCheck leaves in the register of the
   result, -1 for no. The bounds that they give (Moby.bsphere) are in 1024ths. */
void check_scaled_vector_bsphere(char *bounds, float distance) {
    char sphere[16];
    scale_vector(sphere, bounds, 1.0f / 1024.0f);
    FastBSphereCheck(sphere, distance);
}

typedef int u128 __attribute__((mode(TI)));

/* To which points of a path can something go in a straight line, without crossing a wall? Gives a bit for each point,
   so a path can have 32 at most. The walls are other paths: `walls` holds their numbers. With a radius, the line from
   both sides of the body to the point has to be free. */
int compute_clear_path_point_mask(int *walls, int wall_count, int path_index, float radius, float *pos) {
    char *path = novalis_paths[path_index]; /* LevelPath */
    int mask = 0;
    int point;
    int j;
    int crosses;
    float side[4];
    float left[4];
    float right[4];
    float up[4];

    float body = radius;
    for (point = 0; point < *(int *)path; point++) {
        crosses = 0;
        for (j = 0; j < wall_count; j++) {
            if (body != 0.0f) {
                char *place = path + (point * 16 + 16);
                *(u128 *)up = 0;
                up[2] = 1.0f;
                FastVecSub(side, pos, place);
                FastVecCross(side, side, up);
                vec_scale_to_length(side, side, body);
                FastVecSub(left, pos, side);
                FastVecAdd(right, pos, side);
                if (line_crosses_path(walls[j], left, place) != 0) {
                    crosses = 1;
                } else if (line_crosses_path(walls[j], right, place) != 0) {
                    crosses = 1;
                }
            } else {
                if (line_crosses_path(walls[j], pos, path + (point * 16 + 16)) != 0)
                    crosses = 1;
            }
            if (crosses)
                break;
        }
        if (!crosses)
            mask |= 1 << point;
    }
    return mask;
}

/* Finds the points to go to first on the shortest way, counted in points, between two sets of them. It starts with the
   points that see the goal, and adds step by step all points that see one of those, until some are in `from`. The w of
   each point holds which others it sees (find_straight_ways_between_path_points). 0: there is no way. */
int expand_path_mask_to_intersection(int path_index, int from, int reached) {
    char *path = novalis_paths[path_index];
    int step;
    int point;
    int grown;
    for (step = 0; step < 32; step++) {
        if (from & reached) {
            return from & reached;
        }
        grown = reached;
        for (point = 0; point < 32; point++) {
            if ((reached >> point) & 1) {
                grown |= *(int *)(path + 28 + point * 16); /* LevelPath.points[].w */
            }
        }
        reached = grown;
    }
    return 0;
}
LINKER_REMNANT("asm/overlays", func_L01_00277CA0);
int expand_path_mask_to_intersection(int idx, int a, int mask);
typedef int OvlQuad __attribute__((mode(TI)));
typedef struct { /* LevelPath, whose points can be copied with qcopy */
    s32 count;
    u8 pad04[12];
    Vec4 points[1];
} Path;

/* KEPT: compute_clear_path_point_mask with the radius third, which is the order that this caller works them out in */
extern s32 compute_clear_path_point_mask_v(s32 *walls, s32 wall_count, f32 radius, s32 path_index,
                                           Vec4 *pos) __asm__("func_L01_00277A38");

/* Where should a walker at `pos` go next, to get to `target` without crossing a wall? Gives the target itself when the
   way is free, else a point of the path: of those that are free to go to and on a shortest way, the one nearest to the
   target. The walls are paths too: `walls` holds their numbers. Returns 0 when there is no way.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/gameplay/state/00276a48.c, FUN_L01_00276fe8. */
s32 follow_path(s32 *walls, s32 wall_count, s32 path_index, f32 radius, Vec4 *pos, Vec4 *target, Vec4 *out) {
    Vec4 side;
    Vec4 left;
    Vec4 right;
    Path *path;
    s32 hit = 0;
    s32 mask;
    s32 best;
    s32 i;
    s32 j;
    f32 nearest;
    f32 x;
    s32 from_mask, to_mask;

    for (j = 0; j < wall_count; j++) {
        if (radius != 0.0f) {
            FastVecSub(&side, pos, target);
            vec_scale_to_length(&side, &side, radius);
            /* a quarter turn */
            x = side.f[0];
            side.f[3] = x;
            side.f[0] = side.f[1];
            side.f[1] = -x;
            FastVecSub(&left, pos, &side);
            FastVecAdd(&right, pos, &side);
            if (line_crosses_path(walls[j], &left, target)) {
                hit = 1;
            } else if (line_crosses_path(walls[j], &right, target)) {
                hit = 1;
            }
        } else if (line_crosses_path(walls[j], pos, target)) {
            hit = 1;
        }
        if (hit)
            break;
    }
    if (hit) {
        path = novalis_paths[path_index];
        from_mask = compute_clear_path_point_mask_v(walls, wall_count, radius, path_index, pos);
        to_mask = compute_clear_path_point_mask_v(walls, wall_count, radius, path_index, target);
        mask = expand_path_mask_to_intersection(path_index, from_mask, to_mask);
        if (mask != 0) {
            nearest = 10000.0f;
            best = -1;
            for (i = 0; i < path->count; i++) {
                if ((mask >> i) & 1) {
                    f32 distance = vec_distance_xy(&path->points[i], target);
                    if (distance < nearest) {
                        nearest = distance;
                        best = i;
                    }
                }
            }
            if (best >= 0) {
                qcopy(out, &path->points[best]);
                return 1;
            }
        }
        return 0;
    }
    qcopy(out, target);
    return 1;
}

/* Does the hero stand on this moby, or hang from its edge? */
int is_hero_on_moby(Moby *m) {
    struct Hero *hero = &g_hero;

    if (hero->state.control_mode == HERO_MODE_LEDGE || hero->state.current == HERO_STATE_LEDGE_JUMP) {
        if (hero->ledge_moby == m) {
            return 1;
        }
    } else if (hero->air_frames.s == 0 && hero->ground_moby == m) {
        return 1;
    }
    return 0;
}
INCLUDE_ASM("asm/overlays", func_L01_00278FE0);
extern CutsceneState novalis_cutscene_state;

/* Has the hero stand in front of a moby after the scene that starts now, at a distance, and look at it. */
void set_hero_in_front_of_moby_after_scene(float distance, Moby *moby) {
    novalis_cutscene_state.moves_hero = 1;
    qcopy(&novalis_cutscene_state.hero_pos, &moby->pos);
    novalis_cutscene_state.hero_pos.f[0] += FastCos(moby->rot.z) * distance;
    novalis_cutscene_state.hero_pos.f[1] += FastSin(moby->rot.z) * distance;
    clear_vector(&novalis_cutscene_state.hero_rot);
    novalis_cutscene_state.hero_rot.f[2] = FastAddRots(moby->rot.z, DEG(180));
}

/* Drops the 4 to 7 bolts of a thing that breaks, before what spawn_randomized_bolt_drop makes of that number. Without a
   flag that function drops nothing, so there are bolts only when the hero is nearer than 7. */
void spawn_proximity_gated_bolts(Moby *moby) {
    int flags = 0;
    if (vec_distance_xy(&moby->pos, &g_hero.motion.pos) < 7.0f) {
        flags = 2;
    }
    spawn_randomized_bolt_drop(moby, 4, 7, flags, -1);
}
LINKER_REMNANT("asm/overlays", func_L01_00279AC0);

/* Puts a moby of another class where one is, in the same size and light: what is left of a thing that breaks. */
void spawn_moby_from_placement(struct Moby *src, int oClass) {
    struct Moby *m = (struct Moby *)CreateMoby(oClass);
    if (m != 0) {
        m->draw_dist = 255;
        m->visible = 1;
        m->scale = m->scale * (src->scale / src->pclass->scale);
        qcopy(&m->pos, &src->pos);
        qcopy(&m->rot, &src->rot);
        m->light = src->light;
        m->update_dist = 0;
        m->flags = 0;
        moby_build_matrix(m);
    }
}
