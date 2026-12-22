#ifndef PVARS_BLARG_SHIP_H
#define PVARS_BLARG_SHIP_H

#include "structs/target_info.h"
#include "structs/vector.h"

/* Moby.state of a ship. */
enum BlargShipState {
    BLARG_SHIP_STARTS = 0,
    BLARG_SHIP_ON_PATH = 1,
    BLARG_SHIP_SHOT_DOWN = 2,
    BLARG_SHIP_AWAY = 3, /* comes back when nobody looks */
    BLARG_SHIP_WAITS = 4, /* one that hunts: hidden until the jet, or a turret in the Fleet, calls it */
    BLARG_SHIP_HUNTS = 5, /* the same one: stays in front of the hero and fires */
    BLARG_SHIP_HUNTER_HIT = 6
};

/* A Blarg ship (MOBY_CLASS_BLARG_SHIP_1319) and the ships of the Fleet that fly in the same way. */
typedef struct BlargShipVars {
    MobyTargetInfo info; /* 0x00 */
    u8 pad_40[32];
    s32 path; /* 0x60 row of pokitaru_paths */
    s32 point; /* 0x64 the point of the path it comes from */
    f32 progress; /* 0x68 from that point to the next one, 0 to 1 */
    f32 speed; /* 0x6C on the path: progress per frame; below 0 it flies the other way. Of a hunter: metres per frame */
    f32 side_angle; /* 0x70 on which side of the path it flies */
    f32 side_turn; /* 0x74 per frame. BUG: the sum is not kept, so side_angle never changes */
    f32 side_distance; /* 0x78 how far from the path */
    u8 pad_7C[4];
    f32 move_speed; /* 0x80 how fast it goes to its place beside the path */
    s32 away_timer; /* 0x84 */
    s32 hunter; /* 0x88 not 0: one that hunts the hero; which corner of the picture it takes */
    f32 yaw_speed; /* 0x8C */
    f32 pitch_speed; /* 0x90 */
    f32 lead; /* 0x94 how far ahead of the hero it aims */
    s32 seen_timer; /* 0x98 */
    u8 pad_9C[20];
    Vec4 hero_pos; /* 0xB0 in the last frame */
    Vec4 trail[2][16]; /* 0xC0 where the tips of its wings were */
    s32 trail_count; /* 0x2C0 */
    s32 trail_head; /* 0x2C4 the newest point */
    s32 *trail_frame; /* 0x2C8 the last frame that drew the trails of the whole group */
} BlargShipVars;

#endif /* PVARS_BLARG_SHIP_H */
