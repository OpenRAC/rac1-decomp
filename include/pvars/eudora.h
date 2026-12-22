#ifndef PVARS_EUDORA_H
#define PVARS_EUDORA_H

/* Mobys of Blackwater City on Eudora (level 4) that several files of the level share. */

#include "structs/moby.h"
#include "structs/vector.h"

#define SWARM_CONTROLLER_CLASS \
    MOBY_CLASS_BUTTERFLY_SWARM_CONTROLLER /* what the butterflies fly around; it is not seen */

/* A member of a swarm (steer_swarm_member, move_swarm_member). A pull is a direction with a
   size; all pulls are added and then get the size SwarmGains.pull. */
typedef struct SwarmMember {
    Vec4 pull; /* 0x00 the sum for this frame */
    Vec4 velocity; /* 0x10 per frame */
    Vec4 heading; /* 0x20 pulls it with SwarmGains.heading; the butterflies do not use it */
    Vec4 drift; /* 0x30 a pull that changes at random */
    f32 drift_size; /* 0x40 */
    s16 drift_timer; /* 0x44 until the next change */
    u8 pad_46[2];
    f32 climb; /* 0x48 its pull up and down is divided by this; 0: it stays on the ground */
    f32 sight; /* 0x4C it looks at others from this close */
    Moby *leader; /* 0x50 0 none */
    Vec4 *place; /* 0x54 it stays around this, 0 none */
    s32 unk_58; /* 0x58 only written, 0 */
    s16 area_path; /* 0x5C it stays in the area that this path goes around, -1 none */
    s16 avoid_count; /* 0x5E */
    s16 avoid_class[8]; /* 0x60 it keeps away from these mobys */
    f32 avoid_weight[8]; /* 0x70 how much */
    f32 avoid_distance[8]; /* 0x90 the distances are measured in this */
} SwarmMember;
typedef char swarm_member_size[(sizeof(SwarmMember) == 0xB0) ? 1 : -1];

/* What the two functions get with it. All swarms of the level share one. */
typedef struct SwarmGains {
    f32 heading; /* 0x00 */
    f32 place; /* 0x04 the pull to the leader and to the place */
    f32 area; /* 0x08 back into the area */
    f32 wall; /* 0x0C away from walls and from the ground */
    f32 radius; /* 0x10 of the ball around a member, in metres */
    f32 unk_14; /* 0x14 only written, 1 */
    f32 pull; /* 0x18 size of all pulls together */
    f32 speed; /* 0x1C how far a member goes in this frame */
} SwarmGains;

#endif /* PVARS_EUDORA_H */
