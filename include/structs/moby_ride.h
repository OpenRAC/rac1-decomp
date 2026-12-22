#ifndef STRUCTS_MOBY_RIDE_H
#define STRUCTS_MOBY_RIDE_H

#include "structs/vector.h"

/* How a moby moved and turned in this frame, for what stands on it (RotateWithMoby, pose_from_moby_space). */
typedef struct MobyRide {
    Vec4 turn; /* 0x00 */
    Vec4 step; /* 0x10 */
    u8 pad_20[28];
    s32 flags; /* 0x3C MOBY_RIDE_* */
} MobyRide;

#define MOBY_RIDE_LEDGE 1 /* the hero can hang from its edge, as MOBY_INFO_LEDGE */
#define MOBY_RIDE_KEEP_SPEED 2 /* a jump off it keeps all of its speed */
#define MOBY_RIDE_FULL_STEP 4 /* what hangs on it moves with the whole step, and gets its place in the moby again */

#endif /* STRUCTS_MOBY_RIDE_H */
