#ifndef PVARS_FLYING_PIECE_H
#define PVARS_FLYING_PIECE_H

#include "structs/moby.h"
#include "structs/vector.h"

/* Variables of a piece of something that broke, on its way through the air (flying_piece_update). */
typedef struct FlyingPieceVars {
    s32 life; /* 0x00 frames until it starts to fade */
    s32 pivot_joint; /* 0x04 it turns around this point of the model; 0: around pivot */
    Moby *source; /* 0x08 it does not bounce off this moby (launch_flying_piece does not set it), 0 none */
    s32 radius; /* 0x0C for collisions, in 1024ths */
    Vec4 pivot; /* 0x10 in the space of the piece */
    f32 spin[3]; /* 0x20 turn per frame around x, y and z */
    u8 pad_2C[4];
    Vec4 velocity; /* 0x30 per frame */
} FlyingPieceVars;
typedef char flying_piece_vars_size[(sizeof(FlyingPieceVars) == 0x40) ? 1 : -1];

/* Moby.state */
enum FlyingPieceState {
    FLYING_PIECE_PLACED = 0, /* part of the scenery, not broken yet */
    FLYING_PIECE_FLIES = 1,
    FLYING_PIECE_RESTS = 2 /* until something launches it */
};

#endif /* PVARS_FLYING_PIECE_H */
