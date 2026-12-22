/* How the butterflies of Eudora (level 4) steer: what pulls a member of a swarm, and its move for a frame. big_axebot.c
   has the butterflies and calls both. Then the sky of the level, which draw code of the level calls. The tests against
   the area of a path are in polygon_segment_xy.c. Starts at 0x001F2F68 (was fastfunc_001F2F68.c). */
#include "common.h"
#include "include_asm.h"
#include "structs/hero.h"
#include "structs/moby.h"
#include "game/render/skyfunc.h"
#include "overlays/shared/sky_particles.h"
#include "asm_functions/shared_levels.h"
#include "data/level_04.h"
#include "enums/level.h"
#include "asm_functions/executable.h"
#include "game/render/vuchain.h"
#include "overlays/l04_eudora/polygon_segment_xy.h"
#include "game/moby/mobyutil.h"
#include "structs/gs_packet.h"
#include "structs/collision.h"
#include "structs/path.h"
#include "pvars/eudora.h"
#include "overlays/l04_eudora/polygon_edge_collision.h"
#include "enums/ground_type.h"

/* Which of the `count` points is closest to the moby, over the ground. */
int find_nearest_point_index_xy(Moby *moby, Vec4 *points, int count) {
    int nearest = -1;
    int i;
    float nearest_dist = 32767.0f;
    for (i = 0; i < count; i++) {
        float dist = vec_distance_xy(&moby->pos, &points[i]);
        if (dist < nearest_dist) {
            nearest_dist = dist;
            nearest = i;
        }
    }
    return nearest;
}

extern LevelPath *eudora_paths[];
extern CollisionHit eudora_coll_hit; /* what the last collision test found */
extern Hero g_hero;

extern int truncate_float_to_s32(float);

/* Works out where a member of a swarm wants to go in this frame (member->pull). The pulls are added: away from the
   edge of its area, along its own heading, to the middle of the area, to its leader, to its place, away from the
   mobys of the classes in avoid_class (the hero too, if their class is one of them), away from walls or the ground,
   and a random one. When another one is closer than its own radius, only the way from that one counts. `list` are
   the `count` mobys of the swarm. The butterflies have no area, no leader and no heading, and keep away from each
   other and the log ships. */
void steer_swarm_member(Moby **list, int count, Moby *moby, SwarmMember *member, SwarmGains *gains) {
    Vec4 edge;
    Vec4 way;
    Vec4 unset;
    Vec4 above;
    Vec4 below;
    Vec4 slope;
    LevelPath *path;
    Moby *other;
    int is_outside;
    Moby *too_close;
    int nearest;
    int i;
    int middle;
    int row;
    int next;
    int before;
    float unset_dist;
    float size;
    float other_size;
    float ratio;

    clear_vector(member);
    /* BUG: nothing sets this vector, so the distance is by chance. It was a place to stay close to (assumed). */
    unset_dist = fast_vec_dist(&moby->pos, &unset);
    nearest = 0;
    path = 0;
    is_outside = 0;
    too_close = 0;
    if (member->area_path != -1) {
        path = eudora_paths[member->area_path];
        nearest = find_nearest_point_index_xy(moby, path->points, path->count);
        is_outside = find_closest_polygon_edge_point(&edge, &moby->pos, path->points, path->count);
        if (is_outside == 0) {
            /* Away from the edge, stronger when it is close. */
            FastVecSub(&way, &edge, &moby->pos);
            size = FastVecLength(&way);
            if (size != 0.0f) {
                size = -gains->area / (size * size);
            } else {
                size = -1000.0f;
            }
        } else {
            /* Back to the edge. */
            FastVecSub(&way, &edge, &moby->pos);
            size = FastVecLength(&way) + 3.0f;
            if (unset_dist < size) {
                size = size * (gains->area * size);
            } else {
                size = 10000.0f;
            }
        }
        vec_scale_to_length(&way, &way, size);
        FastVecAdd(member, member, &way);
    }
    if (gains->heading != 0.0f) {
        vec_scale_to_length(&way, &member->heading, gains->heading);
        FastVecAdd(member, member, &way);
    }
    if (member->leader == moby) {
        /* The leader goes on as it goes. */
        qcopy(&way, &member->velocity);
        vec_scale_to_length(&way, &way, gains->place);
        FastVecAdd(member, member, &way);
    } else {
        if (member->area_path != -1) {
            /* The middle of three points of the area: the one of the closest point and its neighbours that is farthest
               from `unset`, and the points before and after it. */
            middle = nearest;
            size = fast_vec_dist(&path->points[nearest], &unset);
            next = 0;
            if (nearest + 1 < path->count) {
                next = nearest + 1;
            }
            other_size = fast_vec_dist(&path->points[next], &unset);
            if (size < other_size) {
                middle = next;
                size = other_size;
            }
            next = nearest - 1;
            if (next < 0) {
                next = path->count - 1;
            }
            if (size < fast_vec_dist(&path->points[next], &unset)) {
                middle = next;
            }
            next = 0;
            if (middle + 1 < path->count) {
                next = middle + 1;
            }
            before = middle - 1;
            if (before <= -1) {
                before = path->count - 1;
            }
            FastVecAdd(&way, &path->points[next], &path->points[before]);
            FastVecAdd(&way, &way, &path->points[middle]);
            FastVecScale(&way, &way, 0.33333334f);
            if (is_outside == 0) {
                FastVecSub(&way, &way, &moby->pos);
                size = FastVecLength(&way);
                vec_scale_to_length(&way, &way, size * (size * size * gains->area));
                FastVecAdd(member, member, &way);
            }
        }
        if (member->leader != 0) {
            FastVecSub(&way, &member->leader->pos, &moby->pos);
            if (FastVecLength(&way) < unset_dist) {
                size = FastVecLength(&way);
                vec_scale_to_length(&way, &way, size * (size * size * gains->place));
                FastVecAdd(member, member, &way);
            }
        }
        if (member->place != 0) {
            way.f[0] = member->place->f[0] - moby->pos.x;
            way.f[1] = member->place->f[1] - moby->pos.y;
            way.f[2] = member->place->f[2] - moby->pos.z;
            if (FastVecLength(&way) < unset_dist) {
                size = FastVecLength(&way);
                vec_scale_to_length(&way, &way, size * (size * size * gains->place));
                FastVecAdd(member, member, &way);
            }
        }
        for (i = 0; i < count + 1; i++) {
            if (i < count) {
                other = list[i];
            } else {
                other = g_hero.moby;
            }
            row = 0;
            if (*(s8 *)&other->state < 0 || moby == other) {
                continue;
            }
            size = fast_vec_dist(&moby->pos, &other->pos);
            if (member->sight < size) {
                continue;
            }
            do {
                if (other->oclass == member->avoid_class[row]) {
                    break;
                }
                row++;
            } while (row < member->avoid_count);
            if (row < member->avoid_count) {
                if (size < gains->radius) {
                    too_close = other;
                    break;
                }
                ratio = size / member->avoid_distance[row];
                if (ratio != 0.0f) {
                    ratio = member->avoid_weight[row] / (ratio * ratio);
                } else {
                    ratio = 1000.0f;
                }
                FastVecSub(&way, &moby->pos, &other->pos);
                vec_scale_to_length(&way, &way, ratio);
                FastVecAdd(member, member, &way);
            }
        }
    }
    if (member->climb == 0.0f) {
        /* On the ground: down a slope, and back from a step where the ground ahead is higher than it is. */
        FastVecAdd(&above, &moby->pos, &member->velocity);
        FastVecAdd(&below, &moby->pos, &member->velocity);
        above.f[2] = above.f[2] + 1.5f;
        below.f[2] = 0.01f;
        if (coll_line(&above, &below, COLL_NO_SHAPES, (int)moby, 0) != 0) {
            if (eudora_coll_hit.surface > 0 && eudora_coll_hit.point.f[2] > moby->pos.z) {
                qcopy(&slope, &eudora_coll_hit.normal);
                size = fast_atan2(eudora_coll_hit.normal.f[2], vector_length_xy(&eudora_coll_hit.normal));
                vec_set_length_xy(&slope, &slope, 1.0f);
                FastVecScale(&slope, &slope, gains->wall);
                FastVecAdd(member, member, &slope);
                if (0.4f < size) {
                    FastVecScale(&slope, &slope, gains->wall * (size * 10000.0f));
                    FastVecAdd(member, member, &slope);
                }
                /* BUG: never, because the point is above the moby here. */
                if (0.2f < moby->pos.z - eudora_coll_hit.point.f[2]) {
                    vec_set_length_xy(&slope, &member->velocity, -(gains->wall * 1000.0f));
                    FastVecAdd(member, member, &slope);
                }
            }
        }
    } else {
        if (coll_sphere(gains->radius, &moby->pos, COLL_MOVES, moby) != 0) {
            FastVecSub(&way, eudora_coll_resolved_pos, &moby->pos);
            way.f[2] = way.f[2] + gains->wall;
            vec_scale_to_length(&way, &way, gains->wall);
            FastVecAdd(member, member, &way);
        }
    }
    if (member->climb == 0.0f) {
        vec_set_length_xy(member, member, gains->pull);
        member->pull.f[2] = 0.0f;
    } else {
        vec_scale_to_length(member, member, gains->pull);
        member->pull.f[2] = member->pull.f[2] / member->climb;
    }
    if (FastDecTimer(&member->drift_timer) != 0) {
        member->drift_timer = truncate_float_to_s32(random_float_between(45.0f, 90.0f));
        member->drift.f[0] = random_float_between(0.0f, member->drift_size) - member->drift_size * 0.5f;
        member->drift.f[1] = random_float_between(0.0f, member->drift_size) - member->drift_size * 0.5f;
        if (member->climb != 0.0f) {
            member->drift.f[2] = random_float_between(0.0f, member->drift_size) - member->drift_size * 0.5f;
        } else {
            member->drift.f[2] = 0.0f;
        }
    }
    FastVecAdd(member, member, &member->drift);
    if (too_close != 0) {
        FastVecSub(&way, &moby->pos, &too_close->pos);
        if (member->climb != 0.0f) {
            vec_scale_to_length(member, &way, gains->pull);
        } else {
            vec_set_length_xy(member, &way, gains->pull);
        }
    }
}

/* Moves a member of a swarm for a frame: its pull changes its velocity, whose size is always gains->speed. Then it is
   pushed out of the level, at most six times, with a ball `lift` above its place. It is turned with its back to where
   it goes: the butterfly model looks the other way (assumed). */
void move_swarm_member(Moby *moby, SwarmMember *member, SwarmGains *gains, float lift) {
    int i;
    Vec4 ball;
    Vec4 *velocity = &member->velocity;
    FastVecAdd(velocity, velocity, member);
    vec_scale_to_length(velocity, velocity, gains->speed);
    member->velocity.f[2] = member->velocity.f[2] / member->climb;
    FastVecAdd(&moby->pos, &moby->pos, velocity);
    for (i = 0; i < 6; i++) {
        qcopy(&ball, &moby->pos);
        ball.f[2] = ball.f[2] + lift;
        if (coll_sphere(gains->radius * 0.25f, &ball, COLL_MOVES, moby)) {
            qcopy(&moby->pos, eudora_coll_resolved_pos);
            moby->pos.z = moby->pos.z - lift;
        } else {
            break;
        }
    }
    moby->rot.z = FastAddRots(fast_atan2(member->velocity.f[0], member->velocity.f[1]), DEG(180));
}

extern int g_current_level_index MACRO_ADDR;

extern int depth_buffer_address MACRO_ADDR;
/* Draws the sky. On Eudora its shells turn; the other half of the test is for another level and never runs here.
   Then the GS gets its usual tests for alpha and depth back. */
void l04_draw_level_sky(void) {
    SetupSkyGifPaging();
    if (g_current_level_index == LEVEL_EUDORA) {
        draw_sky_shells_with_fast_and_slow_rotation();
    } else {
        update_sky_shells_static();
    }
    DoSkyGifPaging();
    VU1_addGSregister(GS_REG_TEST, GS_TEST_ALPHA(96) | GS_FAIL_COLOUR | GS_DEPTH_CLOSER);
    VU1_addGSregister(GS_REG_ZBUF, GS_ZBUF_24(depth_buffer_address));
}
