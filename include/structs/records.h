#ifndef RECORDS_H
#define RECORDS_H

/* Small records many level files read through the same layout. */

/* A function-pointer dispatch entry (0x14 bytes) in the camera and mode tables. */
typedef struct {
    char unk_00[8];
    void (*fn_08)(void *);
    char unk_0C[4];
    void (*fn_10)(void *);
} DispatchRec;

/* An animation sequence header. */
/* A frame of an animation, as far as C code reads it. The rotations of the joints come after it. */
typedef struct AnimFrame {
    f32 rate; /* Moby.blend_rate from here to the next frame */
    s16 number; /* its place in the sequence, in sixteenths of a frame */
} AnimFrame;

typedef struct AnimSeq {
    u8 _pad00[16];
    u8 nframes;
    u8 loop_sound; /* 0x11: 255 none */
    u8 trigger_count;
    u8 _pad13;
    s32 triggers; /* 0x14: an offset until the class is registered */
    s32 _pad18;
    AnimFrame *frames[1];
} AnimSeq;

/* Object (TIE) render class header. */
typedef struct ObjectRenderClass {
    s32 lod_tables[3];          /* 0x00: relative offsets to LOD tables */
    s32 unk0C;                  /* 0x0C: relative offset */
    u8 pad10[16];             /* 0x10 */
    u8 lod_counts[3];           /* 0x20: count for each LOD table */
    u8 packet_count;            /* 0x23: count of render packets */
    s16 flags;                  /* 0x24 */
    u16 instance_count;         /* 0x26 */
    void *first_instance;       /* 0x28 */
    s32 packets_offset;         /* 0x2C: relative offset to packets */
    f32 center[3];              /* 0x30: sphere around it */
    f32 radius;                 /* 0x3C */
    f32 unit;                   /* 0x40: the size of one unit of its corners */
    u8 pad44[2];              /* 0x44 */
    s16 class_slot;             /* 0x46 */
    f32 scale;                  /* 0x48 */
} ObjectRenderClass;

/* 0x18 bytes per item, in both the executable and the level overlay. */
typedef struct VendorItemPrice {
    s32 price;            /* 0x00: item purchase price */
    s32 discount_price;   /* 0x04: discount price (Persuader) */
    u16 ammo_price;       /* 0x08: price per ammo round */
    u16 ammo_price_alt;   /* 0x0A: price per ammo round through the PDA */
    u16 pickup_ammo;      /* 0x0C: default rounds in an ammo pickup */
    u16 max_ammo;         /* 0x0E: maximum ammo capacity */
    u8 unk_10[2];         /* 0x10 */
    u16 initial_ammo;     /* 0x12: minimum rounds when the item is first granted */
    u16 golden_price;     /* 0x14: bolts for the golden weapon, with 4 gold bolts */
    u8 unk_16[2];         /* 0x16 */
} VendorItemPrice;

/* Level collectible/save state (gold bolts, level-specific items). */
typedef struct {
    u8 pad0[1108];
    u8 collected[1];
} LevelState;

#endif /* RECORDS_H */
