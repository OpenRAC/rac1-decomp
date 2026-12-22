#ifndef ENUMS_CHEAT_H
#define ENUMS_CHEAT_H

/* Rows of gCheats (on or off) and selector_available (found). */
enum Cheat {
    CHEAT_BIG_HEAD_NPCS = 0,
    CHEAT_BIG_HEAD_RATCHET = 1,
    CHEAT_LONG_TRAILS = 2, /* the trails of ships have up to 16 pieces, not 5 */
    CHEAT_BIG_HEAD_CLANK = 3,
    CHEAT_MIRRORED_LEVELS = 4,
    CHEAT_MIRRORED_HERO = 5, /* swaps left and right in the animations; not in the menu of the cheats */
    CHEAT_HEALTH_INVINCIBLE = 6, /* Nanotech makes the hero invincible for a while */
    CHEAT_BIG_HEAD_ENEMIES = 7
};

#endif /* ENUMS_CHEAT_H */
