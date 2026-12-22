#ifndef PVARS_BATALIA_H
#define PVARS_BATALIA_H

#include "structs/moby.h"
#include "structs/path.h"
#include "structs/target_info.h"
#include "structs/vector.h"

/* Variables of the objects of Batalia (level 8) that more than one file reads. */

#define CANNON_HEALTH 200
#define CANNON_ROCKETS 8
#define CANNON_SHIPS 4

/* The big cannon of the walled city (class 440). The level gives `ships` and `plumber`. */
typedef struct BataliaCannonVars {
    u8 pad_00[64];
    s16 fire_timer; /* 0x40 */
    s16 mount_timer; /* 0x42 runs before the hero may get in again */
    s32 pad_44; /* 0x44 */
    f32 pitch_speed; /* 0x48 per frame */
    f32 yaw_speed; /* 0x4C */
    s16 pad_50; /* 0x50 */
    s16 camera_timer; /* 0x52 */
    s16 barrel; /* 0x54 which of the two fires next */
    s16 pad_56; /* 0x56 */
    s32 health; /* 0x58 CANNON_HEALTH at the start */
    s16 wave_timer; /* 0x5C until the next ship may attack */
    u8 ship; /* 0x5E number of the ship in `ships` that attacks */
    u8 ship_timer; /* 0x5F */
    Moby *rockets[CANNON_ROCKETS]; /* 0x60 that fly to the cannon now */
    s32 ships[CANNON_SHIPS]; /* 0x80 numbers of the four ships in batalia_mobys */
    Moby *guns[2]; /* 0x90 */
    f32 rocket_speed; /* 0x98 per second: 10, and 2.5 more for each ship that is gone */
    s32 plumber; /* 0x9C number of the plumber, who lets the hero in */
    s32 lock_timer; /* 0xA0 goes up while a rocket is in the sights, to half a second, and down again when none is */
    Moby *hatch; /* 0xA4 class 1808: the lid over the seat (assumed) */
    f32 hatch_angle; /* 0xA8 0 until the mission is done, then 90 degrees */
} BataliaCannonVars;

/* Variables of the rocket (MOBY_CLASS_ROCKET_435). The level gives those of the two that stand in the level; a ship
   that attacks the cannon makes the others (spawn_rocket_435_projectile). */
typedef struct GuidedRocketVars {
    MobyTargetInfo info; /* 0x00 */
    f32 pitch; /* 0x40 of its place around the cannon that it goes to first */
    f32 yaw; /* 0x44 */
    f32 distance; /* 0x48 of that place from the cannon */
    Moby *cannon; /* 0x4C its target */
    PathWalk walk; /* 0x50 */
    u8 pad_70[16];
    f32 turn_velocity; /* 0x80 */
    s32 pad_84; /* 0x84 */
    s32 debris_cuboid; /* 0x88 where the pieces appear when it hits */
    f32 start_range; /* 0x8C it starts when the hero is this near to the end of its path */
    s32 number; /* 0x90 of what it breaks: 0 or 1 */
    s32 timer; /* 0x94 */
} GuidedRocketVars;

/* Moby.state */
enum GuidedRocketState {
    ROCKET_STARTS = 0,
    ROCKET_GOES_OUT = 1, /* to its place around the cannon */
    ROCKET_ATTACKS = 2,
    ROCKET_WAITS = 3,
    ROCKET_ON_PATH = 4, /* to what it breaks */
    ROCKET_FLIES_ON = 5, /* from a ship on patrol: turns to a random way until it hits something or is near the hero */
    ROCKET_EXPLODES = 6
};

/* What makes a ship turn as it flies its path. The updates have these three numbers in their code, so they are not
   read. */
typedef struct ShipRoute {
    PathWalk walk; /* 0x00 */
    f32 unk_20; /* 0x20 0.02 (data) */
    f32 unk_24; /* 0x24 0.01 (data) */
    f32 unk_28; /* 0x28 0.035 (data) */
    s32 pad_2C; /* 0x2C */
} ShipRoute;

/* A ship is made of mobys: each hangs with one of its joints on a joint of another one. */
typedef struct ShipPart {
    Moby *moby; /* 0x00 0 when it has come off; the first part is the ship */
    Moby *parent; /* 0x04 */
    s32 joint; /* 0x08 of the part */
    s32 parent_joint; /* 0x0C */
} ShipPart;

/* Moby.state of the ships */
enum ShipState {
    SHIP_STARTS = 0,
    SHIP_ATTACKS = 1, /* round the cannon: fires when the cannon gives it Moby.command 1 */
    SHIP_PATROLS = 2, /* round the city, before the hero is in the cannon */
    SHIP_GOES_TO_ATTACK = 3, /* from the cannon */
    SHIP_EXPLODES = 99
};

/* The large gunship (class 444). Parts 3 and 4 have the guns, 7 to 9 are wheels, then 8 pods for each wheel. */
typedef struct GunshipVars {
    ShipRoute attack; /* 0x00 */
    ShipRoute patrol; /* 0x30 */
    ShipPart parts[34]; /* 0x60 */
    s32 cannon; /* 0x280 its number in batalia_mobys */
    f32 turn_velocity; /* 0x284 */
    s32 fire_timer; /* 0x288 */
    s16 hits; /* 0x28C points since the last pod came off: at GUNSHIP_POD_HITS the next one does */
    s16 sound; /* 0x28E its engine */
} GunshipVars;

/* The two small gunships (class 462). Part 3 is the wheel, part 4 has the gun, 5 to 12 are the pods. */
typedef struct SmallGunshipVars {
    ShipRoute attack; /* 0x00 */
    ShipRoute patrol; /* 0x30 */
    ShipPart parts[13]; /* 0x60 */
    s32 cannon; /* 0x130 */
    f32 turn_velocity; /* 0x134 */
    s16 is_in_cutscene; /* 0x138 not 0: a cutscene moves it ahead on its path */
    s16 fire_timer; /* 0x13A */
    s16 hits; /* 0x13C */
    s16 sound; /* 0x13E */
} SmallGunshipVars;

/* The heavy gunship (class 463). Part 3 is the wheel, part 4 has the gun, 9 to 16 are the pods. */
typedef struct HeavyGunshipVars {
    ShipRoute attack; /* 0x00 */
    ShipRoute patrol; /* 0x30 */
    ShipPart parts[17]; /* 0x60 */
    s32 cannon; /* 0x170 */
    f32 turn_velocity; /* 0x174 */
    s32 fire_timer; /* 0x178 */
    s16 hits; /* 0x17C */
    s16 sound; /* 0x17E */
} HeavyGunshipVars;

#define GUNSHIP_POD_HITS 8 /* so many points for one pod */
#define HEAVY_GUNSHIP_POD_HITS 12

/* Classes of the parts */
#define SHIP_PART_441 441
#define SHIP_PART_442 442
#define SHIP_PART_POD 443 /* eight on each wheel: these come off one by one (assumed name) */
#define SHIP_PART_445 445
#define SHIP_PART_WHEEL 448 /* turns all the time (assumed name) */
#define SHIP_PART_GUN 449 /* of the large ship: aims at the hero */
#define SHIP_PART_450 450
#define SHIP_PART_464 464
#define SHIP_PART_465 465
#define WHEEL_PODS 8
#define WHEEL_FIRST_POD_JOINT 2

/* Moby.state of a part */
#define SHIP_PART_FALLS 1

/* How the fight of the cannon ended, for tell_plumber_result */
#define PLUMBER_HERO_COMES_BACK (-1) /* nothing found sends it */
#define PLUMBER_HERO_LOST 0 /* the cannon was destroyed */
#define PLUMBER_HERO_WON 1 /* all ships are gone */

#endif /* PVARS_BATALIA_H */
