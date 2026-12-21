#ifndef PVARS_FLOOR_BUTTON_H
#define PVARS_FLOOR_BUTTON_H

#include "common.h"

/* Variables of a floor button (class FLOOR_BUTTON) */
typedef struct FloorButtonVars {
    s32 wall_path; /* 0x00 number of a path that is a wall for enemies, -1 none */
    f32 wall_mark; /* 0x04 the pieces of the wall that it opens: those whose points have this w */
    s32 pressed_by_mission; /* 0x08 not 0: it is pressed from the start when Moby.mission is done */
    f32 glow_phase; /* 0x0C an angle */
} FloorButtonVars;
typedef char floor_button_vars_size[(sizeof(FloorButtonVars) == 0x10) ? 1 : -1];

/* Moby.state */
enum FloorButtonState { FLOOR_BUTTON_STARTS = 0, FLOOR_BUTTON_WAITS = 1, FLOOR_BUTTON_IS_PRESSED = 2 };

/* Moby.command is a byte for the use of each object. This is that of a floor button: what it
   opens starts when it is not 0. */
enum ButtonCommand {
    BUTTON_PRESSED = 1,
    BUTTON_PRESSED_BEFORE = 2 /* it was pressed already when the level was loaded */
};

#endif /* PVARS_FLOOR_BUTTON_H */
