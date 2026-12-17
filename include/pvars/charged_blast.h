#ifndef PVARS_CHARGED_BLAST_H
#define PVARS_CHARGED_BLAST_H

#include "structs/moby.h"
#include "structs/vector.h"

/* Charged blast of Giant Clank */
typedef struct ChargedBlastVars {
    Vec4 velocity; /* 0x00 */
    s32 charge_frames; /* 0x10 */
    s32 fly_frames; /* 0x14 */
    u8 pad18[20];
    s16 light; /* 0x2C point light, -1 none */
    s16 charging; /* 0x2E set each frame while Clank still holds it */
} ChargedBlastVars;

#endif /* PVARS_CHARGED_BLAST_H */
