#ifndef PVARS_TESLA_CLAW_H
#define PVARS_TESLA_CLAW_H

#include "structs/moby.h"
#include "structs/vector.h"

/* Tesla Claw (item) */
typedef struct TeslaClawVars {
    Vec4 start; /* 0x00 of the beam */
    Vec4 end; /* 0x10 */
    Moby *target; /* 0x20 the beam bends to two targets at most */
    float reach; /* 0x24 grows while the button is held, but only gives the beam its direction */
    short hold_frames; /* 0x28 how long the beam has stayed on `target` since that was dead or gone, else 0 */
    short hold_frames2;
    int start_timer; /* 0x2C frames until it can be used */
    int light; /* 0x30 point light, -1 none */
    int brightness; /* 0x34 of the light, in frames */
    Moby *target2; /* 0x38 only the gold one has it */
    short ammo_timer; /* 0x3C */
    short point_count; /* 0x3E how many points of the beam are drawn; fewer when it hits a wall */
    short may_change; /* 0x40 1: `target` is dead or gone: no more hits, and it is dropped after 50 ticks, or 5 */
    short may_change2;
    short hit_wait; /* 0x44 no new hit until then; goes down each time ammo is used */
    short hit_wait2;
    int sound; /* 0x48 voice of the beam, -1 none */
} TeslaClawVars;

#endif /* PVARS_TESLA_CLAW_H */
