#ifndef PVARS_POKITARU_H
#define PVARS_POKITARU_H

/* What the files of Pokitaru (level 11) share. See docs/game/pokitaru.md. */

#include "structs/manipulator.h"
#include "structs/moby_ride.h"
#include "structs/path.h"
#include "structs/target_info.h"

/* Entries of gSpecialItems: how far the hero is on Pokitaru. The map shows more of the level with some of them
   (map_filter_l11_0 to map_filter_l11_5). */
enum PokitaruProgress {
    POKITARU_OWNER_IS_SAFE = 84, /* the resort owner got to the far shore */
    POKITARU_WAS_IN_SEWERS = 85,
    POKITARU_BRIDGE_IS_BUILT = 86,
    POKITARU_SEWER_DOOR = 87, /* the first of three */
    POKITARU_CURVED_DOOR_IS_OPEN = 90,
    POKITARU_CURVED_GATE_IS_OPEN = 91
};

/* Rows of saved_mission_state for this level. The mobys of a mission name it in Moby.mission (measured). */
enum PokitaruMission {
    POKITARU_MISSION_SHIPS = 1, /* the flight against the Blarg */
    POKITARU_MISSION_FIRST_BOAT = 2,
    POKITARU_MISSION_OWNER = 3,
    POKITARU_MISSION_SEWERS = 4
};

/* Moby.state of a boat (pokitaru_boat_update) */
enum PokitaruBoatState {
    BOAT_STARTS = 0,
    BOAT_WAITS = 1, /* for the owner, and then the hero */
    BOAT_DRIVES = 2,
    BOAT_WAITS_FOR_PUFFOIDS = 3, /* until the ones at the landing are dead */
    BOAT_RISES = 4,
    BOAT_AT_END = 5
};

/* One of the two boats that take the hero over the bays (MOBY_CLASS_POKITARU_BOAT) */
typedef struct PokitaruBoatVars {
    MobyBlocks blocks; /* 0x000 */
    u8 pad_020[64]; /* a MobyTargetInfo */
    MobyRide ride; /* 0x060 */
    s32 route; /* 0x0A0 in pokitaru_paths */
    s32 unk_0A4; /* 0x0A4 -1 from the level data, nothing reads it */
    s32 deck_path; /* 0x0A8 round the edge of its deck. The boat takes it along */
    s32 deck_shape; /* 0x0AC the same points as seen from the boat */
    s32 rises; /* 0x0B0 1: it goes up when it is there, as a lift to the shore */
    s16 puffoid_group; /* 0x0B4 at its landing */
    s16 pad_0B6;
    s32 goes_to_end; /* 0x0B8 1: the hero was on the other side before (send_boat_to_end) */
    u8 pad_0BC[4];
    s32 camera_is_far; /* 0x0C0 */
    LevelPath *path; /* 0x0C4 */
    s32 idle_voice; /* 0x0C8 -1 none */
    s32 engine_voice; /* 0x0CC */
    f32 speed; /* 0x0D0 per frame */
    s32 next_point; /* 0x0D4 */
    f32 turn_velocity; /* 0x0D8 */
    u8 pad_0DC[4];
    f32 bob_angle; /* 0x0E0 */
    f32 base_z; /* 0x0E4 without the bobbing */
    f32 rock_angles[2]; /* 0x0E8 */
    f32 rotor_angle[4]; /* 0x0F0 */
    Manip rotor[4]; /* 0x100 */
} PokitaruBoatVars;
typedef char pokitaru_boat_vars_size[(sizeof(PokitaruBoatVars) == 0x200) ? 1 : -1];

/* The crates that a Blarg ship leaves for the hero in the jet. They hang from a parachute. */

/* Vars of one square of water */
typedef struct WaterTileVars {
    f32 speed; /* 0x00 of the water that rises or sinks */
    s32 tile; /* 0x04 its number in l11_water_grids */
    s32 moves; /* 0x08 1: the hero has used the Hydrodisplacer here, and it goes to the height of its state */
} WaterTileVars;

#endif /* PVARS_POKITARU_H */
