#ifndef STRUCTS_HIT_RESPONSE_H
#define STRUCTS_HIT_RESPONSE_H

/* What a moby does after a hit: compute_hit_response (ComputeHitResponse in the levels) returns it. */
enum HitResponse {
    HIT_NOTHING = 0,
    HIT_KILLS = 1,
    HIT_KILLS_AND_THROWS = 2,
    HIT_THROWS = 3,
    HIT_THROWS_UP = 4,
    HIT_THROWS_FAR = 5,
    HIT_DROPS = 6,
    HIT_SHAKES = 7,
    HIT_SHAKES_UP = 8,
    HIT_FLASHES = 9,
    HIT_FLASHES_TARGET = 10,
    HIT_IGNORED = 11,
    /* the same weapon again before MobyTargetInfo.hit_timer ended */
    HIT_AGAIN_WEAK_SHOT = 12,
    HIT_AGAIN = 13
};

/* What it writes through its `result` argument. */
enum HitResult {
    HIT_RESULT_NO_MOBY = 0,
    HIT_RESULT_NONE = 1, /* no hit, or one that does not count */
    HIT_RESULT_HIT = 2,
    HIT_RESULT_FIRE = 3,
    HIT_RESULT_STRONG_FIRE = 4
};

/* What sort of hit it is, from HitMessage.kind, strength and source_class: a row of hit_response_table. */
enum HitRow {
    HIT_ROW_HERO = 0, /* source class 1 or 2 */
    HIT_ROW_WRENCH = 1, /* and everything else */
    HIT_ROW_FIRE = 4,
    HIT_ROW_MEDIUM_SHOT = 5,
    HIT_ROW_STRONG_FIRE = 7,
    HIT_ROW_BOMB = 8,
    HIT_ROW_STRONG_SHOT = 9,
    HIT_ROW_BLAST = 10,
    HIT_ROW_WEAK_SHOT = 11,
    HIT_ROW_KIND_7 = 12,
    HIT_ROW_STRONG_BOMB = 13,
    HIT_ROW_KIND_4 = 14,
    HIT_ROW_MEDIUM_BLAST = 15,
    HIT_ROW_STRONG_BLAST = 16,
    HIT_ROW_STRONG_KIND_7 = 17
};

/* HitMessage.kind */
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

#define HIT_WEIGHTS 4 /* of MobyTargetInfo.weight: 0 light to 3 heavy */
#define HIT_WEIGHT_OF_TARGET 4 /* as the last argument: MobyTargetInfo.weight */

/* The `flags` argument: what a hit still does when it comes again before MobyTargetInfo.hit_timer ended. */
#define HIT_AGAIN_FIRE_MOVES 0x1 /* it keeps its response */
#define HIT_AGAIN_FIRE_COUNTS 0x2 /* and its result */
#define HIT_AGAIN_STRONG_FIRE_MOVES 0x4
#define HIT_AGAIN_STRONG_FIRE_COUNTS 0x8
#define HIT_AGAIN_WRENCH_MOVES 0x10
#define HIT_AGAIN_WRENCH_COUNTS 0x20

#endif /* STRUCTS_HIT_RESPONSE_H */
