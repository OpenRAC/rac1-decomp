#ifndef STRUCTS_FLASH_LIGHT_H
#define STRUCTS_FLASH_LIGHT_H

#include "structs/moby.h"
#include "structs/vector.h"

/* How red, green or blue a flash light is, in hundredths. It goes up and down between two values. */
typedef struct FlashColor {
    u8 start;
    u8 max;
    u8 min;
    u8 rise; /* in a frame, times frame_scale */
    u8 fall;
} FlashColor;

/* Moby.state of the light. Its Moby.command counts down the frames until it begins. */
enum FlashLightState { FLASH_LIGHT_STARTS = 0, FLASH_LIGHT_WORKS = 1 };

/* FlashLight.flags: four things that go up and down, each with four bits. The radius has the lowest. */
#define FLASH_RADIUS 0
#define FLASH_RED 4
#define FLASH_GREEN 8
#define FLASH_BLUE 12
/* The four bits, for the radius; shift them for the others. */
#define FLASH_WAITS 1 /* at the top, for color_hold or radius_hold ticks; 0: it stays there */
#define FLASH_IS_WAITING 2
#define FLASH_REPEATS 4 /* goes up again from the bottom */
#define FLASH_FALLS 8 /* it goes down now */
/* This one jumps to a random value between the two instead. */
#define FLASH_RANDOM_RED 0x10000
#define FLASH_RANDOM_GREEN 0x20000
#define FLASH_RANDOM_BLUE 0x40000
#define FLASH_RANDOM_RADIUS 0x80000
/* Where it is: `offset` away from its place. */
#define FLASH_JITTERS 0x100000 /* each frame somewhere else between the place and there */
#define FLASH_JITTERS_IN_BOX 0x200000 /* with it: or anywhere in the box that offset is half of */
#define FLASH_TURNS_WITH_MOBY 0x400000 /* offset turns with the moby it follows */
#define FLASH_NO_OFFSET 0x800000

#define FLASH_NO_END -1 /* FlashLight.life */

/* A light that flares up and goes out again, for spawn_flash_light. */
typedef struct FlashLight {
    Vec4 offset; /* 0x00 */
    u8 strength; /* 0x10 in hundredths */
    FlashColor color[3]; /* 0x11 red, green, blue */
    f32 radius_start; /* 0x20 */
    f32 radius_max; /* 0x24 */
    f32 radius_min; /* 0x28 */
    f32 radius_rise; /* 0x2C in a frame, times frame_scale */
    f32 radius_fall; /* 0x30 */
    s32 life; /* 0x34 frames, or FLASH_NO_END */
    s32 flags; /* 0x38 FLASH_* */
    u8 draw_dist; /* 0x3C */
    u8 color_hold[3]; /* 0x3D ticks it waits at the top */
    u16 color_period[3]; /* 0x40 ticks after which it starts at the bottom again, 0 never */
    u16 radius_period; /* 0x46 the same for the radius, with FLASH_REPEATS */
    u8 radius_hold; /* 0x48 */
    u8 delay; /* 0x49 frames before it starts */
    u8 pad4A[6];
} FlashLight;
typedef char flash_light_size[(sizeof(FlashLight) == 80) ? 1 : -1];

/* The light itself: class FLASH_LIGHT, which is not drawn. */
typedef struct FlashLightVars {
    Vec4A offset; /* 0x00 KEPT: w gets the flags; flash_light_update takes it out and puts it back around each use */
    Vec4f pos; /* 0x10 its place, if it follows nothing; w is not used, as `delay` is in it */
    Moby *follow; /* 0x20 0 none */
    u8 strength; /* 0x24 */
    FlashColor color[3]; /* 0x25 */
    f32 radius_start; /* 0x34 */
    f32 radius_max; /* 0x38 */
    f32 radius_min; /* 0x3C */
    f32 radius_rise; /* 0x40 */
    f32 radius_fall; /* 0x44 */
    s32 life; /* 0x48 frames left */
    s32 flags; /* 0x4C */
    s32 light_slot; /* 0x50 in level_point_lights, -1 none */
    f32 color_now[3]; /* 0x54 1 is full */
    f32 radius; /* 0x60 */
    s32 follow_index; /* 0x64 what to follow, as its place in the array of mobys; -1: `follow` is right */
    u8 color_hold[3]; /* 0x68 */
    u8 radius_hold; /* 0x6B */
    u16 color_period[3]; /* 0x6C */
    u16 radius_period; /* 0x72 */
    s16 color_timer[3]; /* 0x74 */
    s16 radius_timer; /* 0x7A */
    u8 color_hold_timer[3]; /* 0x7C */
    u8 radius_hold_timer; /* 0x7F */
} FlashLightVars;
typedef char flash_light_vars_size[(sizeof(FlashLightVars) == 128) ? 1 : -1];

/* The byte of FlashLightVars.pos.w: the delay until the light sees it. */
#define FLASH_DELAY(vars) (*(u8 *)&(vars)->pos.w)

#endif /* STRUCTS_FLASH_LIGHT_H */
