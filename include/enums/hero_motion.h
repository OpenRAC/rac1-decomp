#ifndef ENUMS_HERO_MOTION_H
#define ENUMS_HERO_MOTION_H

/* Numbers that the files of the hero's movement share (src/overlays/shared/hero_*.c, docs/game/hero_motion.md). Several
   levels have their own copy of the same functions, so the same numbers come back in each of those files. */

#define HERO_ITEM_SLOTS 7 /* Hero.items */
#define HERO_EASE_COUNT 31 /* records in hero_joint_eases */
#define HERO_POS_HISTORY 32 /* Hero.pos_history */

/* A level is 1024 units wide. Nearer to its border than 2 units the hero is lost and starts again. */
#define MAP_EDGE_MIN 2.0f
#define MAP_EDGE_MAX 1022.0f

/* Hero.ledge_flags */
#define HERO_LEDGE_NO_HEADROOM 1 /* no room to stand on the ledge */

/* Hero.attach_flags: what the hero keeps of their place on a platform while they stand still (update_hero_attachment).
   */
#define ATTACH_PLACE 1 /* platform_local_pos holds where they stand in it */
#define ATTACH_YAW 2 /* attach_anchor_rot holds how they stand on it */

/* The Hologuise. */
#define HOLOGUISE_TOGGLE_FRAMES 18 /* to put it on or take it off */
#define SOUND_HOLOGUISE 25 /* of the hero's class */

/* Classes of mobys that only the hero makes. */
#define CLASS_HOLOGUISE 634 /* the body the hero has in the Hologuise */
#define CLASS_CLANK_PACK 1146 /* what Clank wears on the back when the player is Clank */
#define CLASS_ANTENNA_GLOW 1204

/* Animations of CLASS_CLANK_PACK. */
#define CLANK_PACK_ANIM_IDLE 0
#define CLANK_PACK_ANIM_GLIDE 1

/* Hero.antenna_flash_kind: named for the colour of the flash. */
enum AntennaFlash { ANTENNA_FLASH_GREEN = 1, ANTENNA_FLASH_YELLOW = 2, ANTENNA_FLASH_RED = 3, ANTENNA_FLASH_BLUE = 4 };

/* Animation of Ratchet's own moby while the hero is on the back of Giant Clank. */
#define RATCHET_ANIM_ON_GIANT_CLANK 129

/* Whether the player has these, by their place in gHaveMorphORay (the first is the Morph-o-Ray). */
#define HAVE_METAL_DETECTOR (gHaveMorphORay[ITEM_METAL_DETECTOR - ITEM_MORPH_O_RAY])
#define HAVE_MAGNEBOOTS (gHaveMorphORay[ITEM_MAGNEBOOTS - ITEM_MORPH_O_RAY])

#endif /* ENUMS_HERO_MOTION_H */
