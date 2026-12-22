/* Level 05 (Rilgar): the double doors that a floor button opens. See docs/game/rilgar.md.
   A file of its own: it reads level_mobys at its full address, and electric_gate.c does so through $gp.
   Starts at 0x00317B68 (was vendor_00317B68.c). */
#include "common.h"
#include "structs/moby.h"
#include "asm_functions/executable.h"
#include "game/audio/sound.h"

extern Moby *moby_pool_4f60 MACRO_ADDR; /* level_mobys */
extern float g_frame_time_sq MACRO_ADDR;
extern float g_frame_time MACRO_ADDR;

extern float SteerAngleWithVelocity(float *, float, float *, float, float, float);

/* Moby.state of a wing */
enum SwingDoorState { SWING_DOOR_STARTS = 0, SWING_DOOR_IS_SHUT = 1, SWING_DOOR_OPENS = 2 };


/* A wing of the doors (MOBY_CLASS_SWING_DOOR). The level has two doors of two wings each. */
typedef struct SwingDoorVars {
    s32 is_mirrored; /* 0x00 the wing on the other side, which turns the other way */
    f32 velocity; /* 0x04 of rot.z */
    s32 button; /* 0x08 the floor button in level_mobys */
    f32 middle_angle; /* 0x0C Moby.rot.z at the start: shut it is 90 degrees from there, open 40 */
} SwingDoorVars;

/* A wing: shut until its floor button was pressed, then it turns open by 50 degrees and stays so. */
void swing_door_update(Moby *moby) {
    SwingDoorVars *vars = (SwingDoorVars *)moby->pvars;
    float goal;
    switch (moby->state) {
        case SWING_DOOR_STARTS:
            if (vars->is_mirrored != 0) {
                moby->flags |= MOBY_MIRRORED;
            }
            moby->state = SWING_DOOR_IS_SHUT;
            vars->middle_angle = moby->rot.z;
            if (vars->is_mirrored != 0) {
                moby->rot.z = FastSubRots(moby->rot.z, DEG(90));
            } else {
                moby->rot.z = FastAddRots(moby->rot.z, DEG(90));
            }
            /* fall through */
        case SWING_DOOR_IS_SHUT:
            if (moby_pool_4f60[vars->button].command != 0) {
                Moby_PlaySound(0, 0, moby);
                moby->state = SWING_DOOR_OPENS;
            }
            break;
        case SWING_DOOR_OPENS:
            if (vars->is_mirrored != 0) {
                goal = FastSubRots(vars->middle_angle, DEG(40));
            } else {
                goal = FastAddRots(vars->middle_angle, DEG(40));
            }
            SteerAngleWithVelocity(&moby->rot.z, goal, &vars->velocity, g_frame_time_sq * DEG(720),
                                   g_frame_time_sq * DEG(720), g_frame_time * DEG(720));
            break;
    }
}
