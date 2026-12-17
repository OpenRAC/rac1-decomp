#ifndef STRUCTS_SUCK_RECORD_H
#define STRUCTS_SUCK_RECORD_H

#include "structs/moby.h"
#include "structs/vector.h"

/* SuckRecord.state */
enum SuckState {
    SUCK_FREE = 0,
    SUCK_ENDS = 6, /* the shot is over (assumed) */
    SUCK_NEVER = 8 /* the Suck Cannon cannot take it */
};

/* What a moby needs to be taken in and fired by the Suck Cannon. get_moby_suck_cannon_record finds it. */
typedef struct SuckRecord {
    Vec4 pos; /* 0x00 of the cannon */
    Vec4 launch_pos; /* 0x10 */
    Vec4 unk20; /* 0x20 */
    Vec4 unk30; /* 0x30 */
    u8 unk40[8]; /* 0x40 */
    f32 unk48; /* 0x48 */
    u8 pad4C[20];
    Moby *target; /* 0x60 */
    f32 target_dist; /* 0x64 */
    s16 state; /* 0x68 SuckState */
    s16 unk6A; /* 0x6A */
    s32 timer; /* 0x6C */
    u8 *anims; /* 0x70 which animations it plays */
    Moby *other; /* 0x74 */
    s32 unk78; /* 0x78 */
    f32 unk7C; /* 0x7C */
    f32 unk80; /* 0x80 */
    s32 unk84; /* 0x84 */
    s32 unk88; /* 0x88 */
    f32 unk8C; /* 0x8C */
    f32 unk90; /* 0x90 */
    s32 unk94; /* 0x94 */
    s32 unk98; /* 0x98 */
    s16 unk9C; /* 0x9C */
    s16 unk9E; /* 0x9E */
    s32 unkA0; /* 0xA0 */
    s32 unkA4; /* 0xA4 */
    s32 unkA8; /* 0xA8 */
    s32 unkAC; /* 0xAC */
} SuckRecord;
typedef char suck_record_size[(sizeof(SuckRecord) == 176) ? 1 : -1];

#endif /* STRUCTS_SUCK_RECORD_H */
