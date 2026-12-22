#ifndef MOBY_H
#define MOBY_H

/*
 * The moby: the game's 0x100-byte object record, and its class header.
 * One definition for every source file, in place of the private copies
 * candidates carried to land without clashing with their files.
 *
 * Adapted from Lombyte's project (GPL-3.0), the US decompilation:
 * include/rnc/gameplay/entities/moby.h at 88c78925, refreshed from the
 * NTSC decomp (the same project, GPL-3.0) at 4e1f255e. Its layout and
 * field names come from the matched code it cites; the PAL code is the
 * same structure. Class IDs: enums/moby_class.h. See THIRD_PARTY_NOTICES.md.
 */

#include "common.h"
#include "structs/vector.h"
#include "enums/moby_class.h"


struct Manip;
struct GifEntry;
struct AnimSeq;
struct AnimFrame;
struct MobyAnimSlot;

/* A moby class header, pointed to by Moby.pclass. Size unknown;
   only fields some matched function reads are named. */
struct MobyClass {
    void *pieces; /* 0x00 those of the near model, then those of the far one */
    u8 near_count; /* 0x04 pieces of the model from near by */
    u8 far_count; /* 0x05 of the simple one, from lod_dist on */
    u8 metal_part_count; /* parts that shine like metal; not 0: Moby.metal_dist starts at 24 */
    u8 pad_7;
    u8 joint_count; /* 0x08 */
    u8 far_joint_count; /* 0x09 of the simple model */
    u8 pad_A[2];
    u8 seq_count;                     /* number of entries in seqs[] (menu previews clamp the sequence to it) */
    u8 sound_count; /* 0x0D */
    u8 lod_dist; /* goes to Moby.lod_dist */
    u8 has_shadow; /* sets MOBY_HAS_SHADOW */
    u32 collision;                    /* collision data; copied into Moby.collision when a moby is (re)classed */
    u8 pad_14[8];
    /* Lists of joints: how many lists, then where each one is: {u16 count, 2 bytes, u8 joints[]}, the way from joint 0
       down. The joint number of Manip and get_moby_joint_matrices is an index in here, not one of the skeleton. */
    void *retarget_table;
    struct GifEntry *gifs; /* patched by patch_moby_gifs */
    f32 scale; /* default draw scale: copied into Moby.scale, divides it */
    struct VoiceDefinition *sounds; /* 0x28 */
    void **callbacks; /* function-pointer table, called with the moby */
    u8 pad_30[16];
    s32 glow_color; /* not 0: sets MOBY_GLOWS and Moby.glow_color */
    u16 flags; /* initial Moby.flags */
    s16 type; /* class type; 5 (a creature) is tested by targeting code */
    struct AnimSeq *seqs[1]; /* animation sequences, indexed by Moby.seq */
};

/* Moby.flags, the ones that are clear so far (docs/game/data-structures.md) */
enum MobyFlags {
    MOBY_HIDDEN = 0x1, /* not drawn */
    MOBY_NO_UPDATE = 0x2, /* not in the list of the mobys to update */
    MOBY_NO_BOUNDS = 0x4, /* its matrix and bounds are not worked out again each frame */
    MOBY_SEE_THROUGH = 0x8, /* also what is thin is drawn: the alpha test is at 8, not 96, as for a moby that fades */
    MOBY_GLOWS = 0x10, /* glow_color */
    MOBY_NO_ANIM = 0x40, /* its animation does not go on */
    MOBY_HIDDEN_BY_SCENE = 0x80, /* not drawn while a scene plays */
    MOBY_OWN_MATRIX = 0x100, /* its code sets the matrix; rot is not used */
    MOBY_BLENDS_ADD = 0x200, /* its colour is added to what is behind it, not mixed with it */
    MOBY_HAS_SHADOW = 0x400,
    MOBY_IS_TARGET = 0x1000, /* weapons can aim at it */
    MOBY_TAKES_HITS = 0x4000, /* a collision query with a HitInfo gives it the hit */
    MOBY_MIRRORED = 0x8000 /* the y axis of its model points the other way */
};

/* Moby.state: from here on the moby is not there (any more), and 255 ends the list of the mobys. */
#define MOBY_GONE 0x80
#define MOBY_DELETED 253 /* one of the level's own: never used again */
#define MOBY_FREE 254 /* CreateMoby may use it again from Moby.free_until on */
#define MOBY_LIST_END 255

/* Moby.state of the many simple mobys that only set themselves up in their first frame, and then run. */
enum SimpleMobyState { MOBY_STARTS = 0, MOBY_RUNS = 1 };

/* Moby.hit_slot when nothing hit it, and Moby.group when it is in no group. */
#define MOBY_NO_HIT 255
#define MOBY_NO_GROUP 255
/* Moby.mission when it belongs to none, and a mission in saved_mission_state when it is done. */
#define MISSION_NONE 255
#define MISSION_DONE 255

/* MobyClass.type of what lives and fights. */
#define MOBY_TYPE_CREATURE 5
/* The Suck Cannon reaches these two from further away than a creature. What they are is not known. */
#define MOBY_TYPE_7 7
#define MOBY_TYPE_8 8
/* The wrench hits these two in silence. What they are is not known. */
#define MOBY_TYPE_18 18
#define MOBY_TYPE_20 20
#define MOBY_TYPE_BOLT 19

struct Moby {
    Vec4f bsphere;
    Vec4f pos;
    u8 state; /* from MOBY_GONE on it is not there; see above */
    u8 group; /* linked group: index into the level moby-list table level_moby_groups (0xFF: none) */
    u8 class_slot; /* class slot: pclass = moby_class_resources[class_slot] */
    u8 alpha; /* 0x80 by default; 0x40 for the shot that spawn_turret_shot makes */
    struct MobyClass *pclass;
    struct Moby *next;
    f32 scale; /* draw scale (spawn_birdbot_projectile halves it, update_hero_lean_and_sway_parameters divides by it) */
    u8 update_dist; /* out of view it is updated only nearer than this; 0xFF: always. Set by spawners */
    u8 visible; /* 1: it was in view when it was last drawn; then it is updated however far away. Spawners set 1 */
    s16 draw_dist; /* draw distance; 0xFF (0x7F for beams), set by spawners */
    u16 flags;
    u16 occlusion; /* its bit in the occlusion data: byte << 8 | mask; 0x7F80: always seen */
    /* 0x38 */
    union {
        u64 light; /* the light on it: byte 0 is a row of the directional lights, byte 1 another one, byte 2 how much
                      of that one, and the high half is a colour, as in ambient_color */
        u64 free_until; /* of a deleted moby: the frame from which its place may be used again */
    };
    Vec4f rot; /* x: roll, y: pitch, z: yaw, in radians */
    /* The moby shows a pose between frame of seq and next_frame of next_seq. */
    u8 frame;
    u8 next_frame;
    u8 seq; /* 255: a kept pose, and frame is the row of moby_blend_slot_poses (capture_moby_blend_pose) */
    u8 next_seq; /* what it plays, or goes to */
    f32 anim_time; /* 0 to 1: how far from frame to next_frame */
    f32 anim_speed;
    f32 blend_rate; /* 0x5C: what anim_time gains in a frame, times anim_speed */
    struct MobyAnimSlot *anim_slots; /* 0x60: animations of some joints over its own */
    struct Manip *manips;
    struct AnimFrame *cur_frame_data;
    struct AnimFrame *next_frame_data;
    u8 anim_flags; /* MOBY_ANIM_* (structs/moby_anim.h) */
    u8 bounds_frame; /* 0x71: the frame of the sequence that frame_bsphere is of, 0xFF none */
    u8 lod_dist; /* 0x72: from this distance on the simple model is drawn */
    u8 metal_dist; /* 0x73: nearer than this its metal parts are drawn */
    void (*update)(struct Moby *moby);
    u8 *pvars;
    u8 loop_sound; /* 0x7C: the sound that goes with the sequence, 255: none */
    u8 sound_slot; /* slot of voice_pool with its looping sound, 0xFF: none (update_moby_voice) */
    u8 anim_trigger_count;
    u8 shadow_range; /* shadow range in units of 1024; set to 0x17 by seeker_update near D_L09_00166F40 */
    s32 ambient_color; /* 0x80: blue << 16, green << 8, red; from the level's moby records */
    f32 height_min; /* 0x84: its shadow falls between these heights (update_moby_shadow_range); */
    f32 height_max; /* 0x88: at most 4 apart, both 0: none */
    u8 pad8C[4];
    s32 glow_color; /* glow colour (class header + 0x40) */
    u32 collision; /* collision data, from the class header (MobyClass.collision) */
    s32 collision_disable; /* a bit for each collision shape: it is left out. 1 while a glove holds it */
    u32 collision_test; /* 0x9C: number of the last collision test that looked at it (CollisionHit.flags) */
    u8 grid_bounds[4]; /* 0xA0: the cells of the moby grid it is in, 16 metres each: from x, y to x, y */
    u8 hit_slot; /* hit-message slot (0xFF: none) */
    u8 default_anim; /* 0xA5: sequence that a blend to "255" goes to (resolve_moby_animation_id) */
    s16 oclass;
    /* 0xA8: index << 16 at the start; the low half goes up by one when its matrix and bounds are made anew. The
       collision code keeps the unpacked shapes of mobys under this number */
    s32 pose_key;
    s32 index; /* 0xAC: its place in the array of mobys */
    u8 mission; /* 0xB0: index into the level's row of saved_mission_state (MISSION_NONE 255: belongs to none) */
    /* 0xB1: its row in bolt_source_stats, which counts the bolts that came out of it. 255: they are not counted; 254:
       its death is not remembered either */
    u8 bolt_source;
    u16 save_id; /* index into the level collected[]/killed[] tables and save bits level_moby_killed[level][id >> 5] */
    s16 bolts; /* 0xB4: how many bolts it drops when it dies (SetDeathBits); a spawner shares its own out among
                  what it spawns */
    s16 full_bolts; /* 0xB6: how many bolts it was placed with */
    void *parent; /* 0xB8: spawner (bolt source record); its byte 0xB1 is a per-level id (collect_bolt) */
    u8 command; /* external command byte */
    u8 shadow_light; /* 0xBD: the row of shadow_direction that its shadow falls along: 0, the hero 1 */
    u8 padBE[2];
    Vec4f rot_row0; /* 0xC0: rows of the matrix built from rot (euler_rotation_basis) */
    Vec4f rot_row1;
    Vec4f rot_row2;
    Vec4f frame_bsphere; /* 0xF0: the sphere around the model in bounds_frame; kept with the pose of a blend */
};

typedef struct Moby Moby;
typedef struct MobyClass MobyClass;

#endif /* MOBY_H */
