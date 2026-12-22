/* What the hero can do in each level. The hero functions are one source, and each level was built with only the parts
   that it needs. Set HERO_LEVEL to the level number before including this; 0 is the copy in overlays/shared. */
#ifndef HERO_FEATURES_H
#define HERO_FEATURES_H

#include "enums/game_mode.h" /* for the parts in *.inc */

#define HERO_LEVEL_IN(mask) ((((mask) >> HERO_LEVEL) & 1) != 0)
#define L(level) (1 << (level))

/* Ice to run on. */
#define HERO_HAS_ICE HERO_LEVEL_IN(L(0) | L(12) | L(14) | L(17))
/* Ice water (assumed) that kills at once (GROUND_ICE_WATER): state FREEZE_IN_WATER. Also state ELECTRIC_DEATH. */
#define HERO_HAS_ICE_WATER \
    HERO_LEVEL_IN(L(0) | L(1) | L(2) | L(3) | L(5) | L(6) | L(8) | L(11) | L(12) | L(14) | L(16) | L(17))
/* Water to swim or wade in. */
#define HERO_HAS_SWIM HERO_LEVEL_IN(L(0) | L(1) | L(3) | L(5) | L(8) | L(11) | L(12) | L(15) | L(16) | L(17) | L(18))
/* Faucets for the Hydrodisplacer. */
#define HERO_HAS_HYDRODISPLACER HERO_LEVEL_IN(L(0) | L(5) | L(11) | L(12) | L(17) | L(18))
/* Magnetic paths. */
#define HERO_HAS_MAGNEBOOTS HERO_LEVEL_IN(L(0) | L(2) | L(8) | L(12) | L(14) | L(16) | L(17) | L(18))
/* Control mode 16 (HERO_MODE_SLIDE): ground that carries the hero along a path (GROUND_SLIDE). */
#define HERO_HAS_SLIDE HERO_LEVEL_IN(L(0) | L(1) | L(3) | L(5) | L(8) | L(15) | L(16) | L(17) | L(18))
/* Swingshot targets, and the states that share its code. */
#define HERO_HAS_SWINGSHOT \
    HERO_LEVEL_IN(L(0) | L(2) | L(3) | L(5) | L(6) | L(8) | L(11) | L(12) | L(14) | L(15) | L(16) | L(17) | L(18))
/* Grind rails. */
#define HERO_HAS_GRIND HERO_LEVEL_IN(L(0) | L(6) | L(8) | L(14) | L(16) | L(17) | L(18))
/* Rails to hang from by the hands and slide along: state ZIPLINE. */
#define HERO_HAS_ZIPLINE HERO_LEVEL_IN(L(0) | L(3) | L(17))
/* Clank on their own. */
#define HERO_HAS_CLANK HERO_LEVEL_IN(L(0) | L(6) | L(17))
/* Quicksand: stuck, can jump out, goes under (HERO_MODE_QUICKSAND). Also what starts the state on deadly ground. */
#define HERO_HAS_QUICKSAND HERO_LEVEL_IN(L(0) | L(2) | L(5) | L(15) | L(17) | L(18))
/* Ground that burns (GROUND_BURNING): states BURN_JUMP and BURN_DEATH. */
#define HERO_HAS_BURNING_GROUND HERO_LEVEL_IN(L(0) | L(5) | L(6) | L(17))
/* Giant Clank. */
#define HERO_HAS_GIANT_CLANK HERO_LEVEL_IN(L(0) | L(15) | L(18))
/* The hoverboard race. */
#define HERO_HAS_HOVERBOARD HERO_LEVEL_IN(L(5) | L(16))
/* State OLD_HOVERBOARD: left over from another kind of board. Nothing starts it. */
#define HERO_HAS_OLD_HOVERBOARD HERO_LEVEL_IN(L(16))
/* Cranks to turn with the wrench. */
#define HERO_HAS_CRANK HERO_LEVEL_IN(L(0) | L(1) | L(3) | L(8) | L(15) | L(16) | L(17) | L(18))
/* Ground that kills at once (GROUND_DEADLY). Without HERO_HAS_QUICKSAND too it is only noted (on_deadly_ground), and
   the camera ignores it. */
#define HERO_HAS_DEADLY_GROUND \
    HERO_LEVEL_IN(L(0) | L(1) | L(2) | L(3) | L(5) | L(8) | L(11) | L(14) | L(15) | L(16) | L(17) | L(18))

/* The ground type that the hero goes into and not stands on: their collision masks leave it out (COLL_SKIPS_GROUND). It
   goes by what the level has: water, else quicksand, else ice water. */
#define HERO_LIQUID_GROUND (HERO_HAS_SWIM ? GROUND_WATER : HERO_HAS_QUICKSAND ? GROUND_QUICKSAND : GROUND_ICE_WATER)

/* What PAL v2.00 fixed. In US and PAL v1.00 the hero kept the wrong state after the Hologuise came off, and did not
   slip on slippery ground while wearing it. On deadly ground, Clank and Giant Clank got Ratchet's state for it and did
   not die at once (count_hero_death). And with the Magneboots the hero went over to a normal run on ground that is not
   magnetic at any tilt; now only within 45 degrees of upright. */
#if defined(VERSION_US) || defined(VERSION_PAL_V1)
#define HERO_HAS_V200_FIXES 0
#else
#define HERO_HAS_V200_FIXES 1
#endif

/* What only PAL v2.00 has: hovering with the Thruster-Pack also ends when the pack is no longer the item in slot 3.
   NTSC-J has the V200 fixes above, but not this one. */
#if defined(VERSION_US) || defined(VERSION_PAL_V1) || defined(VERSION_JP)
#define HERO_HAS_HOVER_PACK_FIX 0
#else
#define HERO_HAS_HOVER_PACK_FIX 1
#endif

#endif
