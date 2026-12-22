/* The leg rig of a two-legged robot of Eudora (level 4): it keeps the feet in place on the ground while the robot
   walks (structs/leg_rig.h). The woodcut bot uses it: initialize_leg_rig once at the start,
   reset_leg_rig_from_animation when it begins to walk, leg_walker_update for each frame of the walk. The Big Axebot
   calls the last two as well, but only in states that it never comes to. walker_update_gait, in
   overlays/shared/draw_buffers_and_walker_gait.c, chooses the animation. Starts at 0x00293490 (was
   vuchain_00293490.c). */
#include "common.h"
#include "include_asm.h"
#include "structs/vector.h"
#include "structs/moby.h"
#include "structs/collision.h"
#include "structs/leg_rig.h"
#include "asm_functions/shared_levels.h"
#include "data/level_04.h"
#include "game/math/fastfunc.h"
#include "game/moby/mobyutil.h"
#include "asm_functions/executable.h"
#include "game/moby/mobyfunc.h"
#include "game/system/stub.h"
#include "callees.h"
#include "overlays/shared/draw_buffers_and_walker_gait.h"
#include "overlays/shared/animation_frame_range.h"
#include "overlays/shared/frame_counts.h"
#include "overlays/shared/rig_probe_setup.h"
#include "enums/ground_type.h"

/* SpringTurn with its arguments in another order: the order in which GCC 2.95 loads them depends on it. */
extern float SpringTurn_v(float angle, float goal, float *velocity, float accel, float damping,
                          float max) __asm__("func_L00_00259148");

extern CollisionHit eudora_coll_hit;
extern float eudora_coll_hit_point_z;
extern float frame_scale MACRO_ADDR;
extern float g_frame_time MACRO_ADDR;
extern float inv_frame_scale MACRO_ADDR;
extern char invalid_animation_message[];
extern char rig_size_message[];
extern u8 leg_rig_gait_by_anim[LEG_RIG_ANIMS][4];

#define TURN_BACK_MAX (frame_scale * DEG(2))
/* Below this speed, in metres per second, it only turns in place. */
#define TURN_SPEED_LIMIT 0.19f

/* How high the ground is at a point: from 0.75 m above it to 2.5 m below. 0 when there is none. */
float probe_leg_rig_ground_height(float *pos) {
    float below[4];
    float above[4];
    qcopy(below, pos);
    below[2] = below[2] - 2.5f;
    if (below[2] < 0.1f) {
        below[2] = 0.1f;
    }
    qcopy(above, pos);
    above[2] = above[2] + 0.75f;
    if (coll_line(above, below, COLL_NO_SHAPES, 0, 0) != 0) {
        return eudora_coll_hit_point_z;
    }
    return 0.0f;
}

/* How far the legs can turn: a quarter turn outwards and 11.25 degrees inwards. */
void initialize_leg_rig_angle_defaults(Moby *moby, LegRig *rig) {
    rig->legs[0].turn_min = -DEG(11.25);
    rig->legs[0].turn_max = DEG(90);
    rig->legs[1].turn_min = -DEG(90);
    rig->legs[1].turn_max = DEG(11.25);
}

/* Works out the times of the walking animations, finds the feet and puts the turns on the leg joints. The caller has
   filled in anims, the joints and the speeds. */
void initialize_leg_rig(Moby *moby, LegRig *rig) {
    int joints[6];
    float matrix[4][4];
    int i;
    int j;
    int k;

    for (i = 0; i < LEG_RIG_ANIMS; i++) {
        if (rig->anims[i]->id < 0) {
            STUB_printf(invalid_animation_message, i, moby->oclass);
            raise_kernel_trap();
        }
        rig->anims[i]->start = animation_start(moby->class_slot, rig->anims[i]->id);
        rig->anims[i]->length = animation_end(moby->class_slot, rig->anims[i]->id) - rig->anims[i]->start;
        if (rig->anims[i]->length != 0.0f) {
            for (j = 0; j < 2; j++) {
                rig->anims[i]->heel.span[j] =
                    rig->anims[i]->heel.from[j] <= rig->anims[i]->heel.to[j]
                        ? rig->anims[i]->heel.to[j] - rig->anims[i]->heel.from[j]
                        : rig->anims[i]->heel.to[j] + rig->anims[i]->length - rig->anims[i]->heel.from[j];
                rig->anims[i]->toe.span[j] =
                    rig->anims[i]->toe.from[j] <= rig->anims[i]->toe.to[j]
                        ? rig->anims[i]->toe.to[j] - rig->anims[i]->toe.from[j]
                        : rig->anims[i]->toe.to[j] + rig->anims[i]->length - rig->anims[i]->toe.from[j];
            }
            rig->anims[i]->speed = rig->anims[i]->stride / scale_frames(rig->anims[i]->length + rig->anims[i]->length);
        }
    }
    joints[0] = rig->legs[0].heel_joint;
    joints[1] = rig->legs[0].toe_joint;
    joints[2] = rig->legs[1].heel_joint;
    joints[3] = rig->legs[1].toe_joint;
    joints[4] = rig->body_joints[0];
    joints[5] = rig->body_joints[1];
    get_moby_joint_places(moby, 6, joints, rig->points);
    for (k = 0; k < 2; k++) {
        get_moby_joint_matrix_in_level(moby, rig->legs[k].heel_joint, matrix[0]);
        rig->legs[k].upper_turn = 0.0f;
        rig->legs[k].lower_turn = 0.0f;
        rig->legs[k].yaw = fast_atan2(matrix[1][0], matrix[1][1]);
        if (rig->legs[k].upper.attached == 0) {
            AttachManipulator(moby, rig->legs[k].upper_joint, &rig->legs[k].upper);
        }
        if (rig->legs[k].lower.attached == 0) {
            AttachManipulator(moby, rig->legs[k].lower_joint, &rig->legs[k].lower);
        }
    }
    rig->flags = 0;
    rig->gait = GAIT_STANDS;
    rig->tilt = 0.0f;
    rig->tilt_velocity = 0.0f;
    rig->speed = 0.0f;
    rig->turn_velocity = 0.0f;
    rig->collision_lift = 0.0f;
    rig->rise_speed = 0.0f;
    rig->next_ground = 0.0f;
    rig->walk_wait = 0;
    rig->contact = LEG_RIG_HEEL_0 | LEG_RIG_HEEL_1;
    STUB_printf(rig_size_message, sizeof(LegRig));
}

/* Which points stand on the ground at frame `frame` (LegRigContact). In an animation that is not one of the rig's it
   stays as it was. */
int get_leg_rig_contact(Moby *moby, LegRig *rig, float frame) {
    LegRigAnim **anims = rig->anims;
    LegRigAnim *found = 0;
    int i;
    for (i = LEG_RIG_ANIMS - 1; i >= 0; i--) {
        LegRigAnim *anim = *anims++;
        if (anim->id == (int)moby->seq) {
            found = anim;
        }
    }
    if (found == 0) {
        return rig->contact;
    }
    return walker_gait_mask(found, frame);
}

/* Moves the moby and its points up or down to the ground below the feet, or lets it fall, and works out how the ground
   slopes the way it looks. Returns 2 where it is steeper than 45 degrees. */
int update_leg_rig_height_and_tilt(Moby *moby, LegRig *rig) {
    float normals[4];
    float slope[4];
    int ret = 0;
    int climbs = 0;
    int bit = 1;
    int i;
    float dz;
    float count;
    float height;
    float sum;
    float t;

    dz = 0.0f;
    count = dz;
    if (rig->flags & LEG_RIG_IN_AIR) {
        height = probe_ground_height(&moby->pos, 0, 0.5f);
        if (moby->pos.z < height - 0.05f) {
            /* Already below the ground: it goes on falling. */
            dz = moby->pos.z - height;
        } else {
            if (rig->rise_speed < dz && moby->pos.z < height + 0.1f - rig->rise_speed) {
                dz = height - moby->pos.z;
            } else {
                dz = -1.0f;
            }
        }
        rig->tilt = 0.0f;
    } else {
        clear_vector(normals);
        sum = 0.0f;
        /* The two heels: i goes on by 2. */
        for (i = 0; i < 4; i++) {
            Vec4 *point = &rig->points[i];
            if (rig->contact & bit) {
                height = probe_leg_rig_ground_height(point->f);
                sum += height;
                if (0.0f < height) {
                    t = absolute_float(eudora_coll_hit.normal.f[0]);
                    t = t + absolute_float(eudora_coll_hit.normal.f[1]);
                    if (t < absolute_float(eudora_coll_hit.normal.f[2])) {
                        FastVecAdd(normals, normals, &eudora_coll_hit.normal);
                        count += 4.0f;
                        dz += height - point->f[2];
                    }
                }
            }
            i++;
            bit <<= 2;
        }
        if (sum == 0.0f) {
            height = probe_ground_height(&moby->pos, 0, 0.5f);
            if (0.0f < height) {
                count += 4.0f;
                dz += height - moby->pos.z;
            }
        }
        if (normals[0] != 0.0f || normals[1] != 0.0f || normals[2] != 0.0f) {
            slope[0] = FastCos(moby->rot.z);
            slope[1] = FastSin(moby->rot.z);
            slope[2] = 0.0f;
            FastVecCross(slope, slope, normals);
            FastVecCross(slope, slope, normals);
            rig->tilt = fast_atan2(vector_length_xy(slope), slope[2]);
        } else {
            rig->tilt = 0.0f;
        }
        if (0.785398f < absolute_float(rig->tilt)) {
            ret = 2;
        }
        /* In the air between two steps of a run it goes for the ground of the next step already. */
        if (rig->gait == GAIT_RUNS && 0.0f < rig->next_ground && (rig->contact & LEG_RIG_FEET) == 0) {
            t = -fast_atan2(rig->anims[LEG_RIG_RUN]->stride, rig->next_ground - moby->pos.z);
            if (absolute_float(t) < DEG(30)) {
                climbs = 1;
                dz += rig->next_ground - moby->pos.z;
                rig->tilt = t;
                count += 4.0f;
            }
        }
    }
        /* 4 for each place: it goes a quarter of the way in a frame, so that it does not jerk. */
    if (count != 0.0f) {
        dz = dz / count;
    }
    if (rig->flags & LEG_RIG_GOES_DOWN) {
        if (dz < -0.025f) {
            dz = 0.0f;
        }
        rig->rise_speed = 0.0f;
    } else if (-0.025f < dz) {
        /* BUG: the ground is higher than the feet, and it does not go up (assumed). */
        if (0.025f < dz && climbs == 0) {
            dz = 0.0f;
        }
        rig->rise_speed = 0.0f;
    } else {
        rig->rise_speed = rig->rise_speed - rig->gravity;
        dz = rig->rise_speed;
    }
    for (i = 0; i < 6; i++) {
        Vec4 *point = &rig->points[i];
        point->f[2] += dz;
    }
    moby->pos.z = moby->pos.z + dz;
    return ret;
}

/* Turns the leg joints: a foot that stands on the ground keeps its direction while the body turns, half of it with each
   joint, or in a run all of it with the lower one; a foot in the air, and both while the robot stands, go back to
   straight. `contact`: LegRigContact; `yaw` is not used.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l04/runtime/dma/002922d0.c, FUN_L04_00292d48. */
void turn_leg_rig_joints(Moby *moby, LegRig *rig, int contact, float yaw) {
    float joint[4][4];
    float tilt[4];
    float twist;
    float base_yaw;
    float heading;
    LegRigLeg *leg;
    int foot;
    LegRig *row;
    int i;

    foot = LEG_RIG_HEEL_0 | LEG_RIG_TOE_0;
    for (i = 0; i < 2; i++) {
        leg = &rig->legs[i];
        get_moby_joint_matrix_in_level(moby, leg->heel_joint, joint);
        heading = fast_atan2(joint[1][0], joint[1][1]);
        twist = FastAddRots(FastAddRots(FastSubRots(leg->yaw, heading), leg->upper_turn), leg->lower_turn);
        base_yaw = FastSubRots(heading, twist);
        if (rig->gait == GAIT_STANDS || (contact & foot) == 0) {
            leg->upper_turn =
                SpringTurn_v(leg->upper_turn, 0.0f, &rig->legs[i].upper_turn_velocity, 0.1f, 0.1f, TURN_BACK_MAX);
            leg->lower_turn =
                SpringTurn_v(leg->lower_turn, 0.0f, &rig->legs[i].lower_turn_velocity, 0.1f, 0.1f, TURN_BACK_MAX);
        } else {
            if (rig->gait == GAIT_RUNS) {
                leg->upper_turn =
                    SpringTurn_v(leg->upper_turn, 0.0f, &rig->legs[i].upper_turn_velocity, 0.1f, 0.1f, TURN_BACK_MAX);
            } else {
                leg->upper_turn = SpringTurn_v(leg->upper_turn, twist * 0.5f, &rig->legs[i].upper_turn_velocity, 0.1f,
                                               0.1f, TURN_BACK_MAX);
            }
            leg->lower_turn = FastSubRots(twist, leg->upper_turn);
            leg->lower_turn_velocity = 0.0f;
        }
        /* FAKEMATCH: the later fields are read through the rig shifted by one leg stride. */
        row = (LegRig *)((char *)rig + i * sizeof(LegRigLeg));
        if (leg->upper_turn < leg->turn_min) {
            leg->upper_turn = leg->turn_min;
        }
        if (row->legs[0].upper_turn > row->legs[0].turn_max) {
            row->legs[0].upper_turn = row->legs[0].turn_max;
        }
        if (row->legs[0].lower_turn < row->legs[0].turn_min) {
            row->legs[0].lower_turn = row->legs[0].turn_min;
        }
        if (row->legs[0].lower_turn > row->legs[0].turn_max) {
            row->legs[0].lower_turn = row->legs[0].turn_max;
        }
        row->legs[0].yaw = FastAddRots(row->legs[0].upper_turn, base_yaw);
        row->legs[0].yaw = FastAddRots(row->legs[0].lower_turn, row->legs[0].yaw);
        if (row->legs[0].upper.attached) {
            build_axis_rotation_quaternion(&rig->legs[i].upper.quat, 2, row->legs[0].upper_turn);
        }
        if (row->legs[0].lower.attached) {
            build_axis_rotation_quaternion(&rig->legs[i].lower.quat, 2, row->legs[0].lower_turn);
            if (contact & foot) {
                build_axis_rotation_quaternion(tilt, 0, -moby->rot.x);
                multiply_quaternions(&rig->legs[i].lower.quat, &rig->legs[i].lower.quat, tilt);
            }
        }
        foot <<= 2;
    }
}

/* Walks for one frame: at `speed` (per frame, `accel` more or less in each) towards the direction `yaw`. The body moves
   so that the points that stand on the ground stay there. Returns 1 for a wall, 2 for a slope that is too steep or when
   it hardly moved, or both. */
int leg_walker_update(Moby *moby, LegRig *rig, float speed, float yaw, float accel) {
    union {
        int joints[6];
        struct {
            float pos[4]; /* of the ball that must not go into a wall */
            float to_moby[4];
        } ball;
    } u;
    float places[6][4];
    float move[4];
    int ball_type;
    float radius;
    float length;
    float t;
    int contact;
    int res;
    int new_contact;
    int mask;
    int bit;
    int tries;
    int i;
    float count;
    float one;
    LegRigAnim **anims;
    LegRigAnim *anim;

    if (moby->seq != 255) {
        t = get_moby_anim_frame(moby);
    } else {
        t = IntToFloat(moby->next_frame) + animation_start(moby->class_slot, moby->next_seq);
    }
    contact = get_leg_rig_contact(moby, rig, t);
    if (rig->flags & LEG_RIG_IN_AIR) {
        moby->rot.z = SpringTurn_v(moby->rot.z, rig->jump_target.f[3], &rig->turn_velocity, rig->turn_accel,
                                   rig->turn_damping, rig->turn_max);
    } else if (contact & LEG_RIG_FEET) {
        moby->rot.z =
            SpringTurn_v(moby->rot.z, yaw, &rig->turn_velocity, rig->turn_accel, rig->turn_damping, rig->turn_max);
    } else {
        moby->rot.z = SpringTurn_v(moby->rot.z, yaw, &rig->turn_velocity, 0.0f, rig->turn_damping + rig->turn_damping,
                                   rig->turn_max);
    }
    turn_leg_rig_joints(moby, rig, contact, yaw);
    moby->rot.y = SpringTurn_v(moby->rot.y, rig->tilt, &rig->tilt_velocity, 0.005f, 0.01f, frame_scale * DEG_TO_RAD);

    u.joints[0] = rig->legs[0].heel_joint;
    u.joints[1] = rig->legs[0].toe_joint;
    u.joints[2] = rig->legs[1].heel_joint;
    u.joints[3] = rig->legs[1].toe_joint;
    u.joints[4] = rig->body_joints[0];
    u.joints[5] = rig->body_joints[1];
    get_moby_joint_places(moby, 6, u.joints, places);

    if (!(rig->flags & LEG_RIG_IN_AIR)) {
        /* How far the points that stand still went from where they were: the middle of that. */
        mask = contact | (rig->contact & LEG_RIG_BODY);
        count = 0.0f;
        one = 1.0f;
        clear_vector(move);
        bit = 1;
        for (i = 0; i < 6; i++) {
            if (mask & bit) {
                count = count + one;
                FastVecAdd(move, move, &rig->points[i]);
                FastVecSub(move, move, places[i]);
            }
            bit <<= 1;
        }
        divide_vector_xyz(move, move, count);
    } else {
        move[0] = FastCos(rig->jump_target.f[3]) * rig->speed;
        move[1] = FastSin(rig->jump_target.f[3]) * rig->speed;
        move[2] = 0.0f;
    }
    for (i = 0; i < 6; i++) {
        FastVecAdd(&rig->points[i], places[i], move);
    }
    FastVecAdd(&moby->pos, &moby->pos, move);

    new_contact = (contact ^ rig->contact) & contact;
    rig->contact = contact;
    if (rig->max_acceleration < accel) {
        accel = rig->max_acceleration;
    }
    if (rig->speed < speed) {
        rig->speed = rig->speed + accel;
        if (speed < rig->speed) {
            rig->speed = speed;
        }
    } else if (speed < rig->speed) {
        rig->speed = rig->speed - accel;
        if (rig->speed < speed) {
            rig->speed = speed;
        }
    }

    res = update_leg_rig_height_and_tilt(moby, rig);
    walker_update_gait(moby, rig, speed, yaw, accel, new_contact);

    if (!(rig->flags & LEG_RIG_IN_AIR)) {
        /* Push the ball of the class out of the walls, higher while it climbs. */
        get_collision_shape_in_world(moby, 0, &ball_type, u.ball.pos, &radius, &length);
        if (moby->next_seq == rig->anims[LEG_RIG_CLIMB]->id || moby->next_seq == rig->anims[LEG_RIG_STEP_UP_1]->id ||
            moby->next_seq == rig->anims[LEG_RIG_STEP_UP_0]->id) {
            rig->collision_lift = rig->step_height + rig->step_height;
        } else if (moby->next_seq == rig->anims[LEG_RIG_RUN]->id && (rig->contact & LEG_RIG_FEET)) {
            rig->collision_lift = rig->step_height + rig->step_height;
        } else if (moby->next_seq == moby->seq) {
            rig->collision_lift = rig->collision_lift * 0.9f;
        }
        u.ball.pos[2] = u.ball.pos[2] + rig->collision_lift;
        length = length - rig->collision_lift;
        FastVecSub(u.ball.to_moby, &moby->pos, u.ball.pos);
        for (tries = 0; tries < 8 && rig_probe(radius, length, u.ball.pos, COLL_MOVES, moby); tries++) {
            qcopy(u.ball.pos, eudora_coll_resolved_pos);
            res |= 1;
        }
        FastVecSub(places, u.ball.pos, &moby->pos);
        FastVecAdd(&moby->pos, u.ball.pos, u.ball.to_moby);
        /* BUG: it is the way from Moby.pos to the ball that it measures, not how far the moby went. */
        if (vector_length_xy(places) < rig->speed * 0.5f) {
            res |= 2;
        }
    }

    u.joints[0] = rig->legs[0].heel_joint;
    u.joints[1] = rig->legs[0].toe_joint;
    u.joints[2] = rig->legs[1].heel_joint;
    u.joints[3] = rig->legs[1].toe_joint;
    u.joints[4] = rig->body_joints[0];
    u.joints[5] = rig->body_joints[1];
    get_moby_joint_places(moby, 6, u.joints, rig->points);

    /* The animation goes as fast as it walks. */
    if (rig->gait == GAIT_LANDS_0 && moby->seq == rig->anims[LEG_RIG_LAND_0]->id) {
        return res;
    }
    moby->anim_speed = 1.0f;
    if (rig->gait != GAIT_STANDS) {
        anims = rig->anims;
        for (i = 0; i < LEG_RIG_ANIMS; i++, anims++) {
            if (rig->anims[i]->id == moby->seq) {
                if (!(rig->speed < g_frame_time * TURN_SPEED_LIMIT) ||
                    !(FastDiffRots(moby->rot.z, yaw) > 0.092399783f /* 5.3 degrees */) ||
                    !(speed < g_frame_time * TURN_SPEED_LIMIT)) {
                    anim = rig->anims[i];
                    t = rig->speed;
                } else {
                    t = g_frame_time * TURN_SPEED_LIMIT;
                    anim = *anims;
                }
                moby->anim_speed = inv_frame_scale * absolute_float(t / anim->speed);
                break;
            }
        }
    }
    return res;
}

/* Makes the rig fit the animation that plays, when the robot begins to walk again after something else.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l04/runtime/dma/002922d0.c, FUN_L04_00295de8. */
void reset_leg_rig_from_animation(Moby *moby, LegRig *rig) {
    int joints[6];
    float matrix[4][4];
    float frame;
    int i;
    int j;
    LegRigAnim **anims;

    joints[0] = rig->legs[0].heel_joint;
    joints[1] = rig->legs[0].toe_joint;
    joints[2] = rig->legs[1].heel_joint;
    joints[3] = rig->legs[1].toe_joint;
    joints[4] = rig->body_joints[0];
    joints[5] = rig->body_joints[1];
    get_moby_joint_places(moby, 6, joints, rig->points);
    for (i = 0; i < 2; i++) {
        get_moby_joint_matrix_in_level(moby, rig->legs[i].heel_joint, matrix[0]);
        rig->legs[i].upper_turn = 0.0f;
        rig->legs[i].lower_turn = 0.0f;
        rig->legs[i].yaw = fast_atan2(matrix[1][0], matrix[1][1]);
        if (rig->legs[i].upper.attached == 0) {
            AttachManipulator(moby, rig->legs[i].upper_joint, &rig->legs[i].upper);
        }
        if (rig->legs[i].lower.attached == 0) {
            AttachManipulator(moby, rig->legs[i].lower_joint, &rig->legs[i].lower);
        }
    }
    if (moby->seq != 255) {
        frame = get_moby_anim_frame(moby);
    } else {
        frame = IntToFloat(moby->next_frame);
        frame += animation_start(moby->class_slot, moby->next_seq);
    }
    rig->contact = LEG_RIG_HEEL_0 | LEG_RIG_HEEL_1;
    rig->speed = 0.0f;
    rig->gait = GAIT_STANDS;
    anims = rig->anims;
    for (j = LEG_RIG_ANIMS - 1; j >= 0; j--, anims++) {
        if ((*anims)->id == moby->next_seq) {
            rig->speed = absolute_float(moby->anim_speed * (*anims)->speed);
            /* BUG: the table (data) has GAIT_STOPS for LEG_RIG_RUN and GAIT_RUNS for the animation after it, so a robot
               that runs gets the gait in which it stops. */
            rig->gait = leg_rig_gait_by_anim[LEG_RIG_ANIMS - 1 - j][0];
        }
    }
    rig->contact = get_leg_rig_contact(moby, rig, frame);
    rig->tilt = 0.0f;
    rig->tilt_velocity = 0.0f;
    rig->turn_velocity = 0.0f;
    rig->collision_lift = 0.0f;
    rig->rise_speed = 0.0f;
    rig->next_ground = 0.0f;
    rig->walk_wait = 0;
}
