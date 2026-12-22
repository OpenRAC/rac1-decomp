#ifndef STRUCTS_HIT_MESSAGE_H
#define STRUCTS_HIT_MESSAGE_H

#include "structs/vector.h"

struct Moby;

/* HitMessage.push.w when the sender chose the push. A number nothing else has. */
#define HIT_PUSH_MARK 5627.9248f

/* HitInfo.flags: what kind of thing sends the hit. MobyGetHitMessage takes a mask, and finds a hit that has one of its
   bits. What a bit is for follows from who sends it and who looks for it. */
#define HIT_HURTS_HERO 0x1 /* the hits the hero looks for */
#define HIT_FROM_MOBY 0x10000 /* nearly every hit has it */
#define HIT_BREAKS_METAL 0x20000 /* the hero's own body and gadgets: metal crates break only by it */
#define HIT_FROM_GUN 0x40000 /* shells of the big guns: some walls and barriers look only for it */
#define HIT_FROM_GIANT_CLANK 0x80000 /* his punch and his charged blast */
#define HIT_ELECTRIC 0x200000 /* the Tesla Claw and the electricity on the rails of Oltanis (assumed: electric) */
#define HIT_FROM_SUCK_CANNON 0x400000 /* a moby that the Suck Cannon shot */
#define HIT_STRONG 0x800000 /* blasts and the hero's weapons (assumed) */
#define HIT_CRATE_TOUCHED 0x1000000 /* not a hit: something only touched it */

/* Bits that go together */
#define HIT_FROM_BLAST (HIT_FROM_MOBY | HIT_STRONG)
#define HIT_FROM_HERO (HIT_FROM_MOBY | HIT_BREAKS_METAL | HIT_STRONG)
#define HIT_HURTS_ENEMIES \
    (HIT_FROM_MOBY | HIT_BREAKS_METAL | HIT_ELECTRIC | 0x100000) /* a mask: the hits that most enemies look for */

/* HitInfo.kind and HitMessage.kind */
enum HitKind {
    HIT_KIND_WRENCH = 0, /* and others that only push */
    HIT_KIND_SHOT = 1,
    HIT_KIND_BOMB = 2,
    HIT_KIND_BLAST = 3,
    HIT_KIND_4 = 4,
    HIT_KIND_FIRE = 5,
    HIT_KIND_7 = 7,
    HIT_KIND_TOUCH = 8 /* the sender did not choose a push */
};

/* A hit as its sender describes it, for coll_line, coll_sphere_mobys and others: HitMessage from push on. */
typedef struct HitInfo {
    Vec4 push; /* 0x00: which way it pushes; w is HIT_PUSH_MARK */
    struct Moby *source; /* 0x10: the moby that sends it */
    s32 flags; /* 0x14 */
    u8 kind; /* 0x18: enum HitKind */
    u8 strength; /* 0x19: up to 1 weak, 2, from 3 on strong; what it does depends on the kind */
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
    s32 ball; /* 0x38: which ball of the target's collision shape was hit; -1 its triangles; 0 from C code */
    s32 pad_3C;
};

typedef struct HitMessage HitMessage;

#endif /* STRUCTS_HIT_MESSAGE_H */
