#ifndef STRUCTS_TARGET_LOCK_H
#define STRUCTS_TARGET_LOCK_H

#include "common.h"
#include "structs/vector.h"

/* TargetLock.result */
enum TargetLockResult {
    LOCK_HERO = 0,
    LOCK_DECOY = 1, /* or a chicken of the Morph-o-Ray */
    LOCK_NONE = 2 /* the hero cannot be a target here */
};

/* What an enemy aims at (FindNearestTargetMoby, FindNearestEligibleMoby). */
typedef struct TargetLock {
    Vec4 pos; /* 0x00 of the target */
    Vec4 rot; /* 0x10 */
    Vec4 ground_point; /* 0x20 the ground below the hero; for others the same as body_point */
    Vec4 body_point; /* 0x30 where to aim */
    struct Moby *moby; /* 0x40 0 none */
    s32 result; /* 0x44 LOCK_* */
} TargetLock;

#endif /* STRUCTS_TARGET_LOCK_H */
