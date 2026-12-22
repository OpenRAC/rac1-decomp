/* Quartu (level 15): how a helicopter (233) moves without going into walls. steer_helicopter in
   gates_helicopters_ultramechs.c calls it. */
#include "common.h"
#include "include_asm.h"
#include "structs/vector.h"
#include "structs/moby.h"
#include "asm_functions/shared_levels.h"
#include "structs/collision.h"
#include "asm_functions/executable.h"

#define MAX_PUSHES 6 /* tries in one frame */

extern CollisionHit quartu_coll_hit; /* what the last test hit */
/* KEPT: the header has the arguments in another order, and then they are loaded in another order too. */
extern int coll_sphere_v(void *, float, int, void *) __asm__("func_L00_001F10E0");

/* Moves a moby by `delta`, with a ball `step` above it that things push away. Only surfaces steeper than 30 degrees
   push. `delta` gets how far it really went. Returns 1 when something was in the way.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l15/math/interpolation/00247e90.c, FUN_L15_00247e90. */
int move_moby_with_sphere_collision(struct Moby *obj, VecQuad *delta, int flags, float step, float radius) {
    Vec4 start;
    Vec4 probe;
    int pushed = 0;
    int i;
    int mask;

    qcopy(&start, &obj->pos);
    FastVecAdd(&obj->pos, &obj->pos, delta);
    i = 0;
    do {
        mask = (flags << 1) & 0x20; /* flag 0x10 of the caller */
        qcopy(&probe, &obj->pos);
        probe.f[2] += step;
        if (coll_sphere_v(&probe, radius, mask | 4, obj) == 0) {
            break;
        }
        if (fast_atan2(quartu_coll_hit.normal.f[2], vector_length_xy(&quartu_coll_hit.normal.f[0])) > DEG(30)) {
            qcopy(&obj->pos, quartu_coll_hit.pushed.f);
            obj->pos.z -= step;
            pushed |= 1;
        }
        i++;
    } while (i < MAX_PUSHES);
    FastVecSub(delta, &obj->pos, &start);
    return pushed;
}
