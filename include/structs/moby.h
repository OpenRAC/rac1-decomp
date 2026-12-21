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
    u8 pad_0[6];
    u8 unk06; /* not 0: Moby.unk73 starts at 24 */
    u8 pad_7[5];
    u8 seq_count;                     /* number of entries in seqs[] (menu previews clamp the sequence to it) */
    u8 sound_count; /* 0x0D */
    u8 unkE; /* goes to Moby.unk72 */
    u8 has_shadow; /* sets MOBY_HAS_SHADOW */
    u32 collision;                    /* collision data; copied into Moby.collision when a moby is (re)classed */
    u8 pad_14[8];
    void *retarget_table;             /* word table, indexed id * 4 + 4 (0024eec0) */
    struct GifEntry *gifs;            /* patched by patch_moby_gifs */
    f32 scale;                        /* default draw scale: copied into Moby.scale, divides it */
    struct VoiceDefinition *sounds; /* 0x28 */
    void **callbacks;                 /* function-pointer table, called with the moby */
    u8 pad_30[16];
    s32 glow_color; /* not 0: sets MOBY_GLOWS and Moby.glow_color */
    u16 flags;                        /* initial Moby.flags */
    s16 type;                         /* class type; 5 (a creature) is tested by targeting code */
    struct AnimSeq *seqs[1];          /* animation sequences, indexed by Moby.seq */
};

/* Moby.flags, the ones that are clear so far (docs/game/data-structures.md) */
enum MobyFlags {
    MOBY_HIDDEN = 0x1, /* not drawn */
    MOBY_NO_UPDATE = 0x2, /* not in the list of the mobys to update */
    MOBY_NO_BOUNDS = 0x4, /* its matrix and bounds are not worked out again each frame */
    MOBY_GLOWS = 0x10, /* glow_color */
    MOBY_NO_ANIM = 0x40, /* its animation does not go on */
    MOBY_HIDDEN_BY_SCENE = 0x80, /* not drawn while a scene plays */
    MOBY_OWN_MATRIX = 0x100, /* its code sets the matrix; rot is not used (assumed) */
    MOBY_FADES = 0x200, /* set while its alpha goes down (assumed) */
    MOBY_HAS_SHADOW = 0x400,
    MOBY_IS_TARGET = 0x1000, /* weapons can aim at it */
    MOBY_MIRRORED = 0x8000 /* the y axis of its model points the other way */
};

/* Moby.state: from here on the moby is not there (any more), and 255 ends the list of the mobys. */
#define MOBY_GONE 0x80
#define MOBY_DELETED 253 /* one of the level's own: never used again */
#define MOBY_FREE 254 /* CreateMoby may use it again from Moby.spawn_frame on */
#define MOBY_LIST_END 255

/* MobyClass.type of what lives and fights. */
#define MOBY_TYPE_CREATURE 5

struct Moby {
    Vec4f bsphere;
    Vec4f pos;
    u8 state;                         /* >= 0xFE: dead, waiting to respawn */
    u8 group; /* linked group: index into the level moby-list table D_Lxx_001ABCC0 (0xFF: none) */
    u8 class_slot; /* class slot: pclass = D_L00_00197300[class_slot] (crate_update) */
    u8 alpha; /* 0x80 by default; 0x40 for the smoke trail spawn_turret_shot spawns */
    struct MobyClass *pclass;
    struct Moby *next;
    f32 scale; /* draw scale (spawn_birdbot_projectile halves it, update_hero_lean_and_sway_parameters divides by it) */
    u8 update_dist; /* update distance; 0xFF (always) or 0x7F for beams, set by spawners */
    u8 visible; /* drawn last frame; set to 1 by spawners */
    s16 draw_dist; /* draw distance; 0xFF (0x7F for beams), set by spawners */
    u16 flags;
    u16 occlusion; /* occlusion bits; 0x7F80 set by spawners */
    u64 spawn_frame; /* of a free moby: the frame from which it may be used again; else the light on it (assumed) */
    Vec4f rot; /* z: yaw (FUN_L00_00266448 compares it with atan2 to the hero) */
    /* The moby shows a pose between frame of seq and next_frame of next_seq. */
    u8 frame;
    u8 next_frame;
    u8 seq; /* 255: a kept pose, and frame is the row of moby_blend_slot_poses (capture_moby_blend_pose) */
    u8 next_seq; /* what it plays, or goes to */
    f32 anim_time; /* 0 to 1: how far from frame to next_frame */
    f32 anim_speed;
    f32 blend_rate; /* 0x5C: what anim_time gains in a frame, before anim_speed */
    struct MobyAnimSlot *anim_slots; /* 0x60: animations of some joints over its own */
    struct Manip *manips;
    struct AnimFrame *cur_frame_data;
    struct AnimFrame *next_frame_data;
    u8 anim_flags; /* MOBY_ANIM_* (structs/moby_anim.h) */
    u8 unk71; /* set to 0xFF when a moby changes class */
    u8 unk72;
    u8 unk73;
    void (*update)(struct Moby *moby);
    u8 *pvars;
    u8 loop_sound; /* 0x7C: the sound that goes with the sequence, 255: none */
    u8 sound_slot; /* D_0013E550 slot of its looping sound, 0xFF: none (advance_hero_animation) */
    u8 anim_trigger_count;
    u8 shadow_range; /* shadow range in units of 1024; set to 0x17 by seeker_update near D_L09_00166F40 */
    s32 unk80; /* colour from the level's moby records, c2 << 16 | c1 << 8 | c0 (func_L00_002422D8) */
    union {
        struct {
            u8 pad84[2];
            s16 unk86; /* compared with 5 (func_L02_002D9F08) */
            u8 pad88[8];
        };
        struct {
            f32 height_min; /* 0x84: lower height bound for collision/probes */
            f32 height_max; /* 0x88: upper height bound for collision/probes */
            u8 pad90_88[4];
        };
    };
    s32 glow_color; /* glow colour (class header + 0x40) */
    u32 collision; /* collision data, from the class header (MobyClass.collision) */
    s32 collision_disable; /* per-primitive collision disable bits; 1 while a carrier holds the moby (glove_of_doom_update) */
    u8 pad9C[4];
    u8 grid_bounds[4]; /* 0xA0: the cells of the moby grid it is in: from x, y to x, y (assumed) */
    u8 hit_slot; /* hit-message slot (0xFF: none) */
    u8 default_anim; /* 0xA5: sequence that a blend to "255" goes to (resolve_moby_animation_id) */
    s16 oclass;
    s32 unkA8; /* unkAC << 16 to start with */
    s32 unkAC; /* its place in the array of mobys */
    u8 mission; /* 0xB0: index into the level's D_0014C050 row (0xFF: not spawned) */
    u8 unkB1; /* set from the level's moby records (func_L00_002422D8) */
    u16 save_id; /* index into the level collected[]/killed[] tables and save bits D_0014C290[level][id >> 5] */
    s16 bolts; /* 0xB4: how many bolts it drops when it dies (SetDeathBits); a spawner shares its own out among
                  what it spawns */
    s16 unkB6; /* set from the level's moby records (func_L00_002422D8) */
    void *parent; /* 0xB8: spawner (bolt source record); its byte 0xB1 is a per-level id (collect_bolt) */
    u8 command; /* external command byte */
    u8 unkBD; /* 0xBD */
    u8 padBE[2];
    Vec4f rot_row0; /* 0xC0: rows of the matrix built from rot (FUN_001fa030) */
    Vec4f rot_row1;
    Vec4f rot_row2;
    Vec4f unkF0; /* 0xF0 kept with the pose of a blend */
};

typedef struct Moby Moby;
typedef struct MobyClass MobyClass;

#endif /* MOBY_H */
