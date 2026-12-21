#ifndef STRUCTS_HIT_MESSAGE_H
#define STRUCTS_HIT_MESSAGE_H

#include "structs/vector.h"

struct Moby;

/* HitMessage.push.w when the sender chose the push. A number nothing else has. */
#define HIT_PUSH_MARK 5627.9248f

/* HitInfo.flags: who sends it. MobyGetHitMessage takes a mask of these bits. */
#define HIT_FROM_MOBY 0x10000
#define HIT_FROM_BLAST 0x810000
#define HIT_FROM_HERO 0x830000
#define HIT_HURTS_ENEMIES 0x330000 /* a mask: the hits that most enemies look for */
#define HIT_HURTS_HERO 0x1 /* a mask: the hits the hero looks for */
#define HIT_CRATE_TOUCHED 0x1000000 /* not a hit: something only touched it */

/* A hit as its sender describes it, for coll_line, coll_sphere_mobys and others: HitMessage from push on. */
typedef struct HitInfo {
    Vec4 push; /* 0x00: which way it pushes; w is HIT_PUSH_MARK */
    struct Moby *source; /* 0x10: the moby that sends it */
    s32 flags; /* 0x14 */
    u8 kind; /* 0x18: what sort of hit it is (assumed) */
    u8 strength; /* 0x19: 1 to 3 (assumed) */
    u16 source_class; /* 0x1A: Moby.oclass of the weapon */
    f32 damage; /* 0x1C */
    s32 has_push; /* 0x20: 1: push is set */
    s32 pad24;
    s32 pad28;
    s32 pad2C;
} HitInfo;

/* What MobyGetHitMessage returns: the hit linked from the moby's hit_slot. */
struct HitMessage {
    Vec4 place; /* 0x00 */
    Vec4 push; /* 0x10: which way it pushes; w is HIT_PUSH_MARK or 0 */
    char *source; /* 0x20: the moby that sent it */
    s32 flags; /* 0x24 */
    u8 kind; /* 0x28: as in HitInfo */
    u8 strength; /* 0x29 */
    s16 source_class; /* 0x2A */
    f32 damage; /* 0x2C: passed to hero_change_health */
    s32 has_push; /* 0x30: bit 0: push is set */
    char *target; /* 0x34: the moby it is for */
    s32 unk38;
    s32 pad_3C;
};

typedef struct HitMessage HitMessage;

#endif /* STRUCTS_HIT_MESSAGE_H */
